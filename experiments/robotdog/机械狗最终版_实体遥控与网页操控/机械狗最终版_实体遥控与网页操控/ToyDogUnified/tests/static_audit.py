"""Final merged project audit plus the latest approved action/mirror audit."""
from final_merge_audit import audit as merge_audit
from current_project_audit import audit as motion_audit
if __name__ == "__main__":
    merge_audit()
    motion_audit()
