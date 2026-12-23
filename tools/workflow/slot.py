"""slot.py <command...>: run a heavy command when fewer than SLOTS other heavy commands run.

All worktrees share the queue through lock files in the workflow folder (.sync of
the main checkout, or WF_SYNC). Each lock belongs to this process, so it is free
again when the process ends, also after a crash. Windows only (msvcrt locks).

search_slot.py is the same queue for searches, with its own locks and idle priority.
"""
import os
import subprocess
import sys
import time

# Heavy jobs at once on this machine. WF_SLOTS overrides it.
SLOTS = 2


def sync_dir():
    """The folder that all worktrees share: WF_SYNC, or .sync in the main checkout."""
    if os.environ.get("WF_SYNC"):
        return os.environ["WF_SYNC"]
    here = os.path.dirname(os.path.abspath(__file__))
    common = subprocess.run(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"],
                            cwd=here, capture_output=True, text=True, check=True).stdout.strip()
    return os.path.join(os.path.dirname(common), ".sync")


def run(names, priority, label):
    """Wait for one of the lock files in names, then run the command of this process."""
    import msvcrt
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    folder = sync_dir()
    os.makedirs(folder, exist_ok=True)
    files = [open(os.path.join(folder, n), "a+") for n in names]
    start = time.time()

    def take():
        for f in files:
            try:
                f.seek(0)
                msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
                return True
            except OSError:
                pass
        return False

    while not take():
        time.sleep(1)
    waited = int(time.time() - start)
    if waited > 3:
        print(f"{label}: waited {waited} s", file=sys.stderr)
    sys.exit(subprocess.call(sys.argv[1:], creationflags=priority))


if __name__ == "__main__":
    n = int(os.environ.get("WF_SLOTS", SLOTS))
    # The names match the first version of this script, so old and new copies share one queue.
    run(["slot.lock" if i == 0 else f"slot{i + 1}.lock" for i in range(n)],
        subprocess.BELOW_NORMAL_PRIORITY_CLASS, "slot.py")
