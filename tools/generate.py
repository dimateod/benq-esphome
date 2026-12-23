"""Generate ESPHome entities and matching wire identifiers from the same tables."""
from pathlib import Path
import json

HERE = Path(__file__).resolve().parent
FW = HERE.parent / 'firmware'

options = {
 'lampm':('Lamp mode',{'Normal':'lnor','Eco':'eco','SmartEco':'seco'}),
 'appmod':('Picture mode',{'Bright':'bright','Living Room':'livingroom','Filmmaker':'filmmaker','Sports':'sport','User 1':'user1','ISF Day':'isfday','ISF Night':'isfnight','3D':'threed','HDR10':'hdr','HLG':'hlg'}),
 'ct':('Colour temperature',{'Normal':'normal','Cool':'cool','Warm':'warm','Lamp native':'native'}),
 'gamma':('Gamma',{n:n for n in '1.8 2.0 2.1 2.2 2.3 2.4 2.5 2.6 BenQ'.split()}),
 'asp':('Aspect ratio',{'Auto':'AUTO','16:9':'16:9','4:3':'4:3'}),
}
toggles={'mute':'Mute','menu':'Menu','sourmenu':'Source menu','BC':'Brilliant Color'}
numbers={'vol':('Volume',20),'bri':('Brightness',100),'con':('Contrast',100),'sharp':('Sharpness',10)}
measures={'ltim':'Lamp hours','tmp1':'Temperature 1 raw','fan1':'Fan 1 speed raw','fan2':'Fan 2 speed raw','fan3':'Fan 3 speed raw','vkeystone':'Vertical keystone','hkeystone':'Horizontal keystone'}
strings={'modelname':'Projector model','sysfwversion':'System firmware','scalerfwversion':'Scaler firmware','mcufwversion':'MCU firmware','ballastfwversion':'Ballast firmware','baud':'Serial baud','pp':'Installation position','Highaltitude':'High altitude mode','led':'LED status','error':'Error report'}
steps=['vol','bri','sharp','vkeystone','hkeystone']
nav=['up','down','left','right','enter','back']
fields=list(options)+list(toggles)+list(numbers)+list(measures)+list(strings)
def period(k):
 if k in strings:return 0
 if k=='ltim':return 3600
 if k in measures:return 60
 if k in ['menu','sourmenu','vol','mute']:return 15
 return 30
def ident(k): return 'bq_'+k.lower()
def enum(k):return 'K_'+k
quote=json.dumps
h=['#pragma once','enum Key { '+', '.join(map(enum,fields+nav))+', K_end };',
   'inline constexpr unsigned field_count = K_up;',
   'inline constexpr const char *names[] = {'+', '.join(map(quote,fields+nav))+'};',
   'inline constexpr unsigned periods[] = {'+', '.join(str(period(k)*1000) for k in fields)+'};']
h+=['inline bool allowed(Key k, const std::string &v) {','  switch(k) {']
for k in fields+nav:
 vals=[]
 if k in options:vals=list(options[k][1].values())
 if k in toggles:vals=['on','off']
 if k in nav:vals=['']
 if k in steps:vals+=['+','-']
 tests=['v == '+quote(x) for x in vals]
 if k in numbers:tests+=['in_range(v, 0, '+str(numbers[k][1])+')']
 if tests:h.append('    case '+enum(k)+': return '+' || '.join(tests)+';')
h+=['    default: return false;','  }','}']
(FW / 'keys.h').write_text('\n'.join(h)+'\n')
base=(HERE / 'controller.yaml.in').read_text()
sections={}
publish=[]
def add(group,name,body='',key=None,diag=False):
    sections.setdefault(group,[]).append('  - platform: template\n    name: '+quote(name)+'\n'+('    id: '+ident(key)+'\n' if key else '')+('    entity_category: diagnostic\n' if diag else '')+body)
def act(k,v):
    return 'controller.adjust('+enum(k)+', '+v+', millis(), *id(command_status));'
def pub(k,code):
    publish.append('case '+enum(k)+': { '+code+' break; }')
def button(k,name,v):
    add('button',name,'    on_press:\n      - lambda: '+act(k,quote(v))+'\n')
for k,(name,values) in options.items():
    body='    options: '+quote(['Unconfirmed',*values])+'\n    initial_option: "Unconfirmed"\n    set_action:\n      - lambda: |-\n'
    code='const char *label = "Unconfirmed"; '
    for label,v in values.items():
        body+='          if (x == '+quote(label)+') '+act(k,quote(v))+'\n'
        code+='if (upper(v) == '+quote(v.upper())+') label = '+quote(label)+'; '
    add('select',name,body,k)
    pub(k,code+f'id({ident(k)})->publish_state(label);')
for k,name in toggles.items():
    body='    restore_mode: DISABLED\n'
    for mode in ['on','off']:
        body+=f'    turn_{mode}_action:\n      - lambda: '+act(k,quote(mode))+'\n'
    add('switch',name,body,k)
    pub(k,f'if (v=="ON" || v=="OFF") id({ident(k)})->publish_state(v=="ON");')
for k,(name,hi) in numbers.items():
    add('number',name,f'''    min_value: 0
    max_value: {hi}
    step: 1
    mode: box
    lambda: return {{}};
    update_interval: never
    set_action:
      - lambda: |-
          if (std::isfinite(x) && x >= 0 && x <= {hi} && x == std::floor(x)) {act(k,'std::to_string(int(x))')}
''',k)
    pub(k,f'id({ident(k)})->publish_state(v.empty() ? NAN : std::atoi(v.c_str()));')
for k,name in measures.items():
    add('sensor',name,'    update_interval: never\n    accuracy_decimals: 0\n'+('    unit_of_measurement: h\n' if k=='ltim' else ''),k,k not in steps)
    pub(k,f'id({ident(k)})->publish_state(v.empty() ? NAN : std::atoi(v.c_str()));')
for k,name in strings.items():
    add('text_sensor',name,'',k,True)
    pub(k,f'id({ident(k)})->publish_state(v.empty() ? "unknown" : v.c_str());')
for k in steps:
    for label,v in [(' up','+'),(' down','-')]:
        button(k,(numbers[k][0] if k in numbers else measures[k])+label,v)
for k in nav:button(k,'Remote '+k,'')
add('button','Read diagnostics','    on_press:\n      - lambda: controller.features.refresh();\n',diag=True)
add('text_sensor','Unavailable settings',key='unavailable',diag=True)
for section,items in sections.items():
    start=section+':\n'
    import re
    if re.search('^'+start,base,re.M):
        base=re.sub('^'+start,lambda m:start+''.join(items),base,count=1,flags=re.M)
    else:base+=start+''.join(items)
at='*id(input_choice), *id(command_status));'
out='''auto &f = controller.features;
if(f.clear_live) {
  for(unsigned i=K_tmp1;i<=K_fan3;i++) f.states[i].clear();
  id(bq_unavailable)->publish_state("No live readings");
  f.clear_live=false;
  id(bq_tmp1)->publish_state(NAN);
  id(bq_fan1)->publish_state(NAN);
  id(bq_fan2)->publish_state(NAN);
  id(bq_fan3)->publish_state(NAN);
}
if (f.changed != K_end) {
  const auto &v = f.states[f.changed];
  switch (f.changed) {
    '''+'\n    '.join(publish)+'''
    default: break;
  }
  std::string missing;
  for(unsigned i=0;i<=K_hkeystone;i++) {
    if((i<=K_sharp || i>=K_vkeystone) && f.states[i].empty()) {
      if(!missing.empty()) missing+=", ";
      missing+=names[i];
    }
  }
  id(bq_unavailable)->publish_state(missing.empty() ? "None" : missing.c_str());
  f.changed = K_end;
}'''
base=base.replace(at,at+'\n'+'\n'.join('          '+l for l in out.splitlines()))
(FW / 'expanded.yaml').write_text('# Generated by tools/generate.py from tools/controller.yaml.in.\n'+base)
