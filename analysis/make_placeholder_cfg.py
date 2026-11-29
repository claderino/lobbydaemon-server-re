import re, os
src = r'D:\service\LobbyDaemon\bin\lobbyd.config.xml'
dst = r'C:\serverside_re\lobby\config\lobbyd.config.xml'
os.makedirs(os.path.dirname(dst), exist_ok=True)
s = open(src, encoding='utf-8').read()

def repl(m):
    name, v = m.group(1), m.group(2)
    if v in ('yes', 'no'):
        v = 'no'
    elif re.fullmatch(r'-?\d+', v):
        v = '0'
    elif '\\' in v or v.startswith('./'):
        v = ''
    return "name='%s' value='%s'" % (name, v)

s = re.sub(r"name='([^']+)' value='([^']*)'", repl, s)
open(dst, 'w', encoding='utf-8', newline='').write(s)
print('placeholder written', len(s))
