std::wstring domain(const Watch& w) {
    if (w.mode == Kind::Startup) {
        return w.commonStartup ? L"MStartupFolder" : L"UStartupFolder";
    }
    if (!w.root) {
        return {};
    }
    std::wstring scope = w.root == HKEY_LOCAL_MACHINE ? L"M" : L"U";
    if (w.mode == Kind::Approval) {
        return scope + w.path.substr(w.path.rfind(L'\\') + 1);
    }
    if (w.mode == Kind::Values &&
        w.path == LR"(SOFTWARE\Microsoft\Windows\CurrentVersion\Run)") {
        return scope + (w.view == KEY_WOW64_32KEY ? L"Run32" : L"Run");
    }
    return {};
}

// Waits for changes and publishes them in batches. Menus, moving the window and
// dragging the scroll bar run their own message loops, during which the window
// calls poll() from a timer.
template <typename Publish>
struct Loop {
    List& list;
    HANDLE stop;
    Publish publish;
    ULONGLONG due = 0, batch = 0;
    bool active = false;

    Loop(List& list, HANDLE stop, Publish publish)
        : list(list), stop(stop), publish(std::move(publish)) {
        for (auto& w : list.rows) {
            if (w->retry && (!due || w->retry < due)) {
                due = w->retry;
            }
        }
    }

    void update(Watch& w) {
        w.dirty = false;
        w.retry = 0;
        // Quiesce the callback before replacing a watch. Since the entire
        // affected key is read again after arming, pending wakes are covered.
        w.disarm();
        if ((w.live || w.open()) && w.scan(&list.stats) && w.bind()) {
            // While the tasks are being read, the result isn't known yet.
            if (!w.reader || !w.reader->running) {
                w.failures = 0;
            }
            return;
        }
        if (w.shared) {
            w.close();
        }
        ++list.stats.errors;
        w.partial = true;
        w.failures = std::min<unsigned>(10, w.failures + 1);
        w.retry = GetTickCount64() +
                  std::min<ULONGLONG>(300000, 1000ull << (w.failures - 1));
    }

    // Reads the locations that changed or whose retry time has come.
    void process(ULONGLONG now) {
        auto& stats = list.stats;
        ++stats.batches;
        const auto added = stats.adds, changed = stats.changed,
                   removed = stats.removed, partial = stats.partial;
        stats.example.clear();
        const bool flush = batch && batch <= now;
        if (flush) {
            batch = 0;
        }
        due = batch;
        stats.registrations.clear();
        // Delay paired approval notifications until the registration has been
        // seen.
        for (bool approval : {false, true}) {
            for (auto& w : list.rows) {
                if (approval != (w->mode == Kind::Approval)) {
                    continue;
                }
                stats.scope = domain(*w);
                if ((w->dirty && flush) ||
                    (!w->dirty && w->retry && w->retry <= now)) {
                    update(*w);
                }
                if (!w->dirty && w->retry && (!due || w->retry < due)) {
                    due = w->retry;
                }
            }
        }
        stats.scope.clear();
        stats.registrations.clear();
        countPartial(list);
        if (added != stats.adds || changed != stats.changed ||
            removed != stats.removed || partial != stats.partial) {
            publish(stats, stats.adds - added, stats.changed - changed,
                    stats.removed - removed);
        }
    }

    void wake(Watch& w) {
        auto& stats = list.stats;
        ++stats.signals;
        if (!w.arm() && !w.open()) {
            w.close();
            ++stats.errors;
        }
        if (w.live && !w.bind()) {
            ++stats.errors;
        }
        w.dirty = true;
        if (!batch) {
            batch = GetTickCount64() + 400;
        }
        if (!due || due > batch) {
            due = batch;
        }
    }

    enum class Wait { Stopped, Nothing, Changed };

    Wait wait(DWORD timeout, bool messages) {
        HANDLE handles[MAXIMUM_WAIT_OBJECTS] = {stop};
        Watch* rows[MAXIMUM_WAIT_OBJECTS]{};
        DWORD n = 1;
        for (auto& w : list.rows) {
            if (w->live && !w->shared) {
                rows[n] = w.get();
                handles[n++] = w->signal;
            }
        }
        const DWORD shared = n;
        if (list.extra.handle) {
            handles[n++] = list.extra.handle;
        }
        const DWORD result =
            messages
                ? MsgWaitForMultipleObjectsEx(n, handles, timeout, QS_ALLINPUT,
                                              MWMO_INPUTAVAILABLE)
                : WaitForMultipleObjects(n, handles, FALSE, timeout);
        if (result == WAIT_TIMEOUT || (messages && result == n)) {
            return Wait::Nothing;
        }
        if (result == WAIT_OBJECT_0) {
            return Wait::Stopped;
        }
        if (result >= n) {
            ++list.stats.errors;
            return Wait::Stopped;
        }
        if (result != shared) {
            wake(*rows[result]);
            return Wait::Changed;
        }
        for (auto& w : list.rows) {
            if (w->shared && w->fired.exchange(false)) {
                wake(*w);
            }
        }
        return Wait::Changed;
    }

    // Does what is due without waiting. Called from inside a message.
    void poll() {
        if (active) {
            return;
        }
        active = true;
        const auto now = GetTickCount64();
        if (due && now >= due) {
            process(now);
        }
        for (int i = 0; i < 64 && wait(0, false) == Wait::Changed; ++i) {
        }
        active = false;
    }

    void run(DWORD duration = INFINITE) {
        countPartial(list);
        publish(list.stats, 0, 0, 0);
        const auto start = GetTickCount64();
        for (;;) {
            auto now = GetTickCount64();
            if ((duration != INFINITE && now - start >= duration) ||
                WaitForSingleObject(stop, 0) != WAIT_TIMEOUT) {
                return;
            }
            MSG msg{};
            for (unsigned i = 0;
                 i < 48 && PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE); i++) {
                if (msg.message == WM_QUIT) {
                    return;
                }
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            // Handling a message can take long, and can call poll().
            now = GetTickCount64();
            if (due && now >= due) {
                active = true;
                process(now);
                active = false;
                continue;
            }
            DWORD timeout = INFINITE;
            if (duration != INFINITE) {
                timeout = duration -
                          DWORD(std::min<ULONGLONG>(duration, now - start));
            }
            if (due) {
                timeout = DWORD(std::min<ULONGLONG>(timeout, due - now));
            }
            if (wait(timeout, true) == Wait::Stopped) {
                return;
            }
        }
    }
};

#ifdef MONITOR_TEST
template <typename Publish>
void loop(List& list, HANDLE stop, Publish publish, DWORD duration = INFINITE) {
    Loop<Publish>(list, stop, publish).run(duration);
}
#endif
