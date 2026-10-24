"""Audit this project against its actual pre-change snapshot, preserving approved actions."""
from pathlib import Path
import hashlib
import json
import sys

ROOT=Path(__file__).resolve().parent.parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(ROOT/'tools'))
from mirror_right_roll import mirror_left_roll

def audit():
    reference=json.loads((ROOT/'tests/current_project_reference.json').read_text(encoding='utf-8'))
    for name,digest in reference['preserved_sources'].items():
        assert hashlib.sha256((ROOT/name).read_bytes()).hexdigest()==digest,'Approved source changed: '+name
    attached=ROOT/reference.get('reference_file','tests/reference/使用成蛙跳.h')
    assert hashlib.sha256(attached.read_bytes()).hexdigest()==reference['reference_sha256'],'Attached reference changed'
    left=(ROOT/'src/actions/RollLeftAction.h').read_text(encoding='utf-8')
    right=(ROOT/'src/actions/RollRightAction.h').read_text(encoding='utf-8')
    assert right==mirror_left_roll(left),'Right roll is not the exact physical mirror'
    prefix=left[left.index('  void configureTimedProgram() {'):left.index('    auto& push=')]
    assert hashlib.sha256(prefix.encode()).hexdigest()==reference['roll_first_two_plan_sha256'],'Roll stages 1/2 changed'
    print('PASS:',len(reference['preserved_sources']),'approved firmware files unchanged; exact left/right mirror; roll stages 1/2 unchanged; attached reference preserved')

if __name__=='__main__': audit()
