"""search_slot.py <command...>: run a permute search when fewer than SLOTS other searches run.

The same queue as slot.py, with its own lock files and idle priority, so that
searches never hold up builds. Windows only.
"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import slot

# Searches at once on this machine. WF_SEARCH_SLOTS overrides it.
SLOTS = 2

if __name__ == "__main__":
    n = int(os.environ.get("WF_SEARCH_SLOTS", SLOTS))
    slot.run([f"search{i + 1}.lock" for i in range(n)], subprocess.IDLE_PRIORITY_CLASS, "search_slot.py")
