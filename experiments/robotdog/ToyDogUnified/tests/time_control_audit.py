"""Freeze pre-upgrade action parameters/planning, hardware and reset implementation."""
from pathlib import Path
import hashlib, json, re, sys
ROOT = Path(__file__).resolve().parent.parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / 'tools'))
from mirror_right_roll import mirror_left_roll

def clean(s): return re.sub(r'//[^\n]*|/\*.*?\*/', '', s, flags=re.S)
def mask(s):
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"', lambda m: ' '*len(m[0]), s, flags=re.S)
def digest(tokens): return hashlib.sha256(json.dumps(tokens, ensure_ascii=False).encode()).hexdigest()
def functions(s):
    masked=mask(s); out={}
    for m in re.finditer(r'(?m)^  (?:[\w:*&<>]+\s+)+([\w]+)\([^;{}]*\)(?:\s+(?:const|override))*\s*\{', masked):
        j=m.end(); depth=1
        while depth: depth+=(masked[j]=='{')-(masked[j]=='}'); j+=1
        out[m[1]]=digest(re.findall(r'"(?:\\.|[^"\\])*"|\w+|[^\s]', clean(s[m.start():j])))
    return out
def parameters(s):
    masked=mask(s); depth=0; out={}
    for i,c in enumerate(masked):
        if c=='{': depth+=1
        elif c=='}': depth-=1
        elif c==';' and depth==1:
            begin=masked.rfind(';',0,i)+1
            match=re.search(r'(?m)^  (?:static\s+)?(?:inline\s+)?(?:constexpr\s+)?(?:const\s+)?(?:float|int|bool|uint\d+_t|int\d+_t|long|Stage|RollStage|RollPushState|HSStage|GStage|PeeStage|FJStage|State)\s+([A-Za-z_]\w*)(?:\[[^;]*?)?\s*=.*?;',masked[begin:i+1],re.S)
            if match: out[match[1]]=digest(re.findall(r'\w+|[^\s]',clean(s[begin+match.start():begin+match.end()])))
    return out
def audit():
    reference=json.loads((ROOT/'tests/time_control_reference.json').read_text(encoding='utf-8'))
    roll_reference=json.loads((ROOT/'tests/roll_full_power_reference.json').read_text(encoding='utf-8'))
    back_path=ROOT/'tests/back_roll_direction_reference.json'
    back_reference=json.loads(back_path.read_text(encoding='utf-8')) if back_path.exists() else {}
    for filename,sha in back_reference.get('preserved_sources',roll_reference['preserved_sources']).items():
        assert hashlib.sha256((ROOT/filename).read_bytes()).hexdigest()==sha, 'Pre-roll source changed: '+filename
    if back_reference:
        assert hashlib.sha256((ROOT/'src/actions/BackRollAction.h').read_bytes()).hexdigest()==back_reference['approved_backroll_source_sha256'], 'Back-roll differs from approved front-direction change'
    parameters_count=functions_count=0
    for filename, item in reference['actions'].items():
        source=(ROOT/'src/actions'/filename).read_text(encoding='utf-8-sig')
        current=parameters(source)
        for name,sha in item['parameters'].items():
            approved=roll_reference['local_parameter_overrides'].get(filename,{}).get(name,sha)
            approved=back_reference.get('local_parameter_overrides',{}).get(filename,{}).get(name,approved)
            assert current.get(name)==approved, f'Original action default changed: {filename}/{name}'
            parameters_count+=1
        if filename=='RollRightAction.h': continue
        current=functions(source)
        for name,sha in item['functions'].items():
            if name in reference['allowed_functions'].get(filename,[]): continue
            assert current.get(name)==sha, f'Unapproved helper/planning change: {filename}/{name}'
            functions_count+=1
    for filename,sha in reference['unchanged_sources'].items():
        assert hashlib.sha256((ROOT/filename).read_bytes()).hexdigest()==sha, filename+' changed'
    assert (ROOT/'src/actions/RollRightAction.h').read_text(encoding='utf-8')==mirror_left_roll((ROOT/'src/actions/RollLeftAction.h').read_text(encoding='utf-8'))
    for path in (ROOT/'src/actions').glob('*.h'):
        for forbidden in ('analogRead','digitalWrite','ledcWrite','delay'):
            assert not re.search(r'\b'+forbidden+r'\s*\(',mask(path.read_text(encoding='utf-8'))),str(path)+': '+forbidden
    assert not (ROOT/'src/hardware/JointController.h').exists(), 'Rejected unified controller reintroduced'
    frozen=json.loads((ROOT/'tests/independent_time_reference.json').read_text(encoding='utf-8'))
    for filename,sha in frozen.items():
        assert hashlib.sha256((ROOT/filename).read_bytes()).hexdigest()==sha, 'Approved gait changed: '+filename
    for name in ('FrogJump','FrontRoll','BackRoll'):
        source=mask((ROOT/f'src/actions/{name}Action.h').read_text(encoding='utf-8'))
        assert not re.search(r'\b(?:adc|filteredSpeed|sampleAll|adcBatchCandidate|adcCandidateAcceptedThisTick)\b',source),name+' still reads feedback'
        assert 'updateTimedProgram' in source, name+' lacks independent time execution'
    greet=mask((ROOT/'src/actions/GreetAction.h').read_text(encoding='utf-8'))
    assert 'updateTimedProgram' in greet and 'holdStage' in greet
    assert 'hold.command' in greet and 'i<2 || !holdStage' in greet and 'hold.setTarget' in greet
    assert 'firstWavePeakADC' not in greet and 'rightFrontFinish' not in greet
    assert 'const float WAVE_CYCLES = 5.5f;' in greet
    pee=mask((ROOT/'src/actions/PeeAction.h').read_text(encoding='utf-8'))
    assert 'supportTargetADC' in pee and 'hold.command' in pee
    assert 'if(i==3) return leg.command' in pee and 'LB_SHAKE_HALF_AMPLITUDE_ADC' in pee
    hs=mask((ROOT/'src/actions/HandstandAction.h').read_text(encoding='utf-8'))
    assert 'kneelTravel' in hs and 'riseTravel' in hs and 'move.progress' in hs
    assert 'poseHold' in hs and 'rearWaveCommand' in hs and 'baseADC' in hs
    assert 'leg.command(' not in hs, 'Handstand still has open-loop motor output'
    print('PASS: preserved firmware sources byte-identical to current snapshot; approved back-roll front direction; three special actions ADC independent; exact left/right mirror')
    print(f'PASS: {parameters_count} original action defaults; {functions_count} unchanged planning/helpers; {len(reference["unchanged_sources"])} unchanged original hardware/reset/network/app sources; exact right mirror; explicit timing-function allowlist')
if __name__=='__main__': audit()
