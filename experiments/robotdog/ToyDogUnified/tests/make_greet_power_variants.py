"""Compile real action variants to verify that tuning lift and hold is independent.
Generated headers live only in the native test build, never firmware src.
"""
from pathlib import Path
import sys,re
ROOT=Path(__file__).resolve().parents[1]
source=(ROOT/'src/actions/GreetAction.h').read_text(encoding='utf-8-sig')
out=Path(sys.argv[1]); out.mkdir(parents=True,exist_ok=True)
def variant(text,name,changes=()):
    text=text.replace('GreetAction',name)
    for before,after in changes:
        assert text.count(before)==1,before
        text=text.replace(before,after)
    for include,relative in [('ActionSupport.h','src/actions/ActionSupport.h'),
                            ('RearPositionHold.h','src/actions/RearPositionHold.h'),
                            ('../app/ActionPolicy.h','src/app/ActionPolicy.h')]:
        text=text.replace(f'"{include}"',f'"{(ROOT/relative).as_posix()}"')
    return text.replace('#pragma once','')
def setting(name):
    return re.search(r'\b'+name+r'\[4\]\s*=\s*\{[^}]+\}',source)[0]
lift=[(setting('RISE_REAR_LIFT_MIN_PWM'), 'RISE_REAR_LIFT_MIN_PWM[4] = {0, 0, 55, 75}'),
      (setting('RISE_REAR_LIFT_MAX_PWM'), 'RISE_REAR_LIFT_MAX_PWM[4] = {0, 0, 95, 115}')]
hold=[(setting('RISE_REAR_HOLD_MIN_PWM'), 'RISE_REAR_HOLD_MIN_PWM[4] = {0, 0, 30, 45}'),
      (setting('RISE_REAR_HOLD_MAX_PWM'), 'RISE_REAR_HOLD_MAX_PWM[4] = {0, 0, 70, 90}')]
reference=(ROOT/'tests/reference/greet_confirmed.h').read_text(encoding='utf-8-sig')
texts=[variant(reference,'GreetConfirmedReference'),variant(source,'GreetLiftTunedAction',lift),
       variant(source,'GreetHoldTunedAction',hold),
       variant(source,'GreetInvalidLiftMin',[(lift[0][0],'RISE_REAR_LIFT_MIN_PWM[4] = {0, 0, 256, 160}')]),
       variant(source,'GreetInvalidHoldMax',[(hold[1][0],'RISE_REAR_HOLD_MAX_PWM[4] = {0, 0, 210, 256}')]),
       variant(source,'GreetInvalidHoldMin',[(hold[0][0],'RISE_REAR_HOLD_MIN_PWM[4] = {0, 0, -1, 160}')])]
(out/'greet_power_variants.h').write_text('#pragma once\n'+'\n'.join(texts),encoding='utf-8')
pee=(ROOT/'tests/reference/pee_before_support.h').read_text(encoding='utf-8-sig')
(out/'pee_reference.h').write_text('#pragma once\n'+variant(pee.replace('PeeAction','PeeReference'),'UnusedClass'),encoding='utf-8')
hs=(ROOT/'tests/reference/handstand_before_adc.h').read_text(encoding='utf-8-sig')
current=(ROOT/'src/actions/HandstandAction.h').read_text(encoding='utf-8-sig')
def hs_variant(name,changes=()):
    return variant(current.replace('HandstandAction',name),'UnusedClass',changes)
hs_texts=[variant(hs.replace('HandstandAction','HandstandReference'),'UnusedClass'),
    hs_variant('HandstandCalibrated',[
      ('HS_S1_FRONT_TRIM_ADC[2] = {0, 0}', 'HS_S1_FRONT_TRIM_ADC[2] = {40, -40}'),
      ('HS_S2_FRONT_TRIM_ADC[2] = {0, 0}', 'HS_S2_FRONT_TRIM_ADC[2] = {32, -32}')]),
    hs_variant('HandstandInvalidKneel',[
      ('HS_S1_FRONT_TRIM_ADC[2] = {0, 0}', 'HS_S1_FRONT_TRIM_ADC[2] = {1249, 0}')]),
    hs_variant('HandstandInvalidRise',[
      ('HS_S2_FRONT_TRIM_ADC[2] = {0, 0}', 'HS_S2_FRONT_TRIM_ADC[2] = {-900, 0}')])]
rise=re.search(r'HS_S2_FRONT_SPAN_ADC\s*=\s*([0-9.]+)f?\s*;',current)
assert rise, 'Missing current handstand rise parameter'
expected='inline constexpr int HANDSTAND_EXPECTED_RISE_ADC = int('+rise[1]+');\n'
(out/'handstand_reference.h').write_text('#pragma once\n'+expected+'\n'.join(hs_texts),encoding='utf-8')
before_sync=(ROOT/'tests/reference/handstand_before_sync.h').read_text(encoding='utf-8-sig')
(out/'handstand_sync_reference.h').write_text('#pragma once\n'+variant(before_sync.replace('HandstandAction','HandstandBeforeSync'),'UnusedClass'),encoding='utf-8')
