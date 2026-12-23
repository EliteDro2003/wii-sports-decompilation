"""var.py <unit> <function>[,<function>...] <variants.py> [diff lines]: try variants that change headers too.

`match.py try` only replaces text in the .cpp. This script also replaces text in headers, in
temporary copies, and shows several functions at once. It never writes to the source.
Run it from the root of a worktree. The variants file defines:
  V = {name: [(file, old, new), ...]}   file is 'cpp', a header next to the unit's own headers
                                        ('RPGolBall.h') or a path below include/ ('egg/math/eggVector.h');
                                        old must occur exactly once
  C = [(file, old, new), ...]           optional edits that every variant gets
  P = {label: regex}                    optional: print group 1 of the regex, searched in our assembly
Output per function: differing lines / the same with register names masked / length difference.
When only registers differ it prints which register became which. WF_VAR_JOBS sets the compiles at once.
"""
import sys,os,re,tempfile,subprocess,difflib
sys.path.insert(0,'tools')  # the match.py of the worktree this runs in
import match as M
from concurrent.futures import ThreadPoolExecutor
unit=M.resolve_unit(sys.argv[1]); fns=sys.argv[2].split(',')
ns={}; exec(open(sys.argv[3],encoding='utf-8').read(),ns)
show=len(sys.argv)>4 and sys.argv[4]
D=os.path.dirname(unit); H=f'include/{D}/'
cmd=M.compile_command(unit); orig=M.disasm(f'build/{M.VERSION}/obj/{unit}.o')
cmd=[c for c in cmd if 'ocache' not in c]; cmd[0]=os.path.abspath(cmd[0])
src=open(M.source_path(unit),encoding='utf-8').read()
def mask(l): return [re.sub(r'\b[rf]\d+\b','R',x) for x in l]
def cnt(a,b): return sum(1 for l in difflib.unified_diff(a,b,n=0,lineterm='') if l[:1] in '+-' and l[:3] not in('+++','---'))
def run(item):
    name,eds=item
    files={'cpp':src}
    for k,o,n in ns.get('C',[])+eds:
        if k not in files: files[k]=open(('include/'+k) if '/' in k else H+k,encoding='utf-8').read()
        if files[k].count(o)!=1: return f'{name}: OLD {files[k].count(o)}x in {k}: {o[:40]!r}'
        files[k]=files[k].replace(o,n)
    with tempfile.TemporaryDirectory(prefix='var_') as t:
        inc=os.path.join(t,'inc'); d=os.path.join(inc,D); os.makedirs(d)
        for k,v in files.items():
            if k!='cpp':
                q=os.path.join(inc,k) if '/' in k else os.path.join(d,k); os.makedirs(os.path.dirname(q),exist_ok=True); open(q,'w',encoding='utf-8',newline='\n').write(v)
        c=os.path.join(t,os.path.basename(unit)+'.cpp'); open(c,'w',encoding='utf-8',newline='\n').write(files['cpp'])
        i=cmd.index('-i')
        r=subprocess.run(cmd[:i]+['-i',inc]+cmd[i:]+['-i','src/'+D,'-c',c,'-o',t],capture_output=True,text=True,errors='replace',creationflags=M.LOW_PRIORITY)
        ob=c[:-4]+'.o'
        if r.returncode or not os.path.exists(ob):
            return f'{name}: FAIL '+' | '.join([l for l in (r.stdout+r.stderr).splitlines() if re.match(r'#\s+(\d+:|Error|\()',l)][:4])
        o=M.disasm(ob); res=[]
        ex=''
        for f in fns:
            a=M.function_lines(orig,f); b=M.function_lines(o,f)
            if b is None: res.append('missing'); continue
            res.append(f'{cnt(a,b)}/{cnt(mask(a),mask(b))}/{len(b)-len(a):+d}')
            if mask(a)==mask(b) and a!=b:
                mp={}
                for x,y in zip(a,b):
                    for p1,q1 in zip(re.findall(r'\b[rf]\d+\b',x),re.findall(r'\b[rf]\d+\b',y)): mp.setdefault(p1,{}).setdefault(q1,0); mp[p1][q1]+=1
                ex+='   '+' '.join(k+'>'+'|'.join(v) for k,v in sorted(mp.items(),key=lambda t:(t[0][0],-int(t[0][1:]))) if list(v)!=[k])
            if ns.get('P'):
                ex+='   ['+' '.join(n+(re.search(r'(?m)^'+pat,'\n'.join(b)) or [0,'-'])[1] for n,pat in ns['P'].items())+']'
            if show: ex+='\n'+'\n'.join(list(difflib.unified_diff(a,b,'orig','ours',n=2,lineterm=''))[2:int(show)])
        return f'{name}: '+' '.join(res)+ex
with ThreadPoolExecutor(int(os.environ.get('WF_VAR_JOBS','3'))) as p:
    for r in p.map(run,ns['V'].items()): print(r,flush=True)
