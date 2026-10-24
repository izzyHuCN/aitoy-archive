from pathlib import Path
import re
import sys

root=Path(__file__).resolve().parent.parent
output=Path(sys.argv[1]); output.mkdir(parents=True,exist_ok=True)
source=(root/'src/actions/FrontRollAction.h').read_text(encoding='utf-8')
for label,value,name in [('zero','0.0f','FrontRollZeroTailTurn'),
                         ('negative','-1.0f','FrontRollNegativeTailTurn'),
                         ('excessive','4097.0f','FrontRollExcessiveTailTurn')]:
    text=source.replace('FrontRollAction',name)
    text,count=re.subn(r'FR_S4_FRONT_EXTRA_TAIL_SPAN_ADC\s*=\s*[^;]+;',
                       'FR_S4_FRONT_EXTRA_TAIL_SPAN_ADC = '+value+';',text)
    assert count==1
    text=text.replace('#include "ActionSupport.h"','#include "'+(root/'src/actions/ActionSupport.h').as_posix()+'"')
    text=text.replace('#include "../app/ActionPolicy.h"','#include "'+(root/'src/app/ActionPolicy.h').as_posix()+'"')
    (output/('frontroll_tail_'+label+'.h')).write_text(text,encoding='utf-8')
