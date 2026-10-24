"""Audit this project against its actual pre-change snapshot, preserving approved actions."""
from pathlib import Path
import hashlib
import json
import re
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
    if reference.get('right_restored_source_sha256'):
        assert hashlib.sha256((ROOT/'src/actions/RollRightAction.h').read_bytes()).hexdigest()==reference['right_restored_source_sha256'],'Restored right-roll source changed'
    if reference.get('roll_right_independent'):
        sides=[('left',left)] if reference.get('right_continuous_timeline') else [('left',left),('right',right)]
        for side,text in sides:
            prefix=text[text.index('  void configureTimedProgram() {'):text.index('    auto& push=')]
            assert hashlib.sha256(prefix.encode()).hexdigest()==reference[f'roll_{side}_first_two_plan_sha256'],side+' roll first stages changed'
    else:
        mirrored=mirror_left_roll(left)
        for name,value in reference.get('right_tuning_overrides',{}).items():
            mirrored,count=re.subn(r'(\b(?:float|const\s+uint32_t)\s+'+re.escape(name)+r'\s*=\s*)[^;]+;',lambda m:m[1]+value+';',mirrored)
            assert count==1,'Invalid approved tuning override: '+name
        assert right==mirrored,'Right roll differs beyond the approved physical mirror and local tuning'
    prefix=left[left.index('  void configureTimedProgram() {'):left.index('    auto& push=')]
    assert hashlib.sha256(prefix.encode()).hexdigest()==reference['roll_first_two_plan_sha256'],'Roll stages 1/2 changed'
    mode='exact pre-support right-roll restoration' if reference.get('right_restored_source_sha256') else 'right continuous time-only timeline' if reference.get('right_continuous_timeline') else 'independent right stage 3' if reference.get('roll_right_independent') else 'exact left/right mirror'
    print('PASS:',len(reference['preserved_sources']),'approved firmware files unchanged;',mode,'; approved right tuning overrides:',reference.get('right_tuning_overrides',{}),'; left roll unchanged; attached reference preserved')

if __name__=='__main__': audit()
