"""Rewrite only own unmerged PR commits; preserve every tree and commit identity/date."""
from pathlib import Path
import json,os,re,subprocess
root=Path('/home/jaime/aros-midihub');repo=root/'build/upstream-pr-prep';out=root/'build/review-camd-2026-10-20'
def git(*args,**kw):return subprocess.check_output(['git','-C',str(repo),*args],**kw)
snapshot=json.loads((out/'open-pr-snapshot.json').read_text())['data']['repository']['pullRequests']['nodes']
prs=[p for p in snapshot if p['author']['login']=='JJDSNT']
allowed={n['commit']['oid'] for p in prs for n in p['commits']['nodes']}
# Newly tested fixes are descendants of the reviewed PR heads.
current={1732:git('rev-parse','review/camd-cluster-notify').decode().strip(),1733:git('rev-parse','review/usb-midi-camd').decode().strip(),1734:git('rev-parse','review/camd-sysex-errors').decode().strip()}
for number,head in current.items():
    old=next(p['headRefOid'] for p in prs if p['number']==number)
    allowed.update(git('rev-list',old+'..'+head).decode().split())
mapping={}
def rewrite(oid):
    if oid not in allowed:return oid
    if oid in mapping:return mapping[oid]
    raw=git('cat-file','commit',oid);header,message=raw.split(b'\n\n',1)
    fields=header.splitlines();tree=next(l[5:].decode() for l in fields if l.startswith(b'tree '))
    parents=[l[7:].decode() for l in fields if l.startswith(b'parent ')]
    newparents=[rewrite(p) for p in parents]
    cleaned=b'\n'.join(l for l in message.splitlines() if not re.search(rb'claude|anthropic',l,re.I)).rstrip()+b'\n'
    if cleaned==message and parents==newparents:
        mapping[oid]=oid;return oid
    env=dict(os.environ)
    for field,prefix in [('author','GIT_AUTHOR_'),('committer','GIT_COMMITTER_')]:
        value=next(l[len(field)+1:].decode() for l in fields if l.startswith(field.encode()+b' '))
        m=re.fullmatch(r'(.*) <([^>]*)> (\d+ [+-]\d{4})',value);assert m,value
        env[prefix+'NAME']=m[1];env[prefix+'EMAIL']=m[2];env[prefix+'DATE']=m[3]
    args=['commit-tree',tree]
    for p in newparents:args+=['-p',p]
    result=git(*args,input=cleaned,env=env).decode().strip()
    assert git('rev-parse',result+'^{tree}').decode().strip()==tree
    assert not re.search(rb'claude|anthropic',git('show','-s','--format=%B',result),re.I)
    mapping[oid]=result;return result
results=[]
for p in prs:
    old=p['headRefOid'];local=current.get(p['number'],old);new=rewrite(local)
    ref='refs/heads/review/clean-pr'+str(p['number'])
    git('update-ref',ref,new)
    results.append({'number':p['number'],'remote':p['headRefName'],'expected':old,'tested':local,'clean':new,'ref':ref})
(out/'clean-heads.json').write_text(json.dumps(results,indent=2)+'\n')
(out/'commit-message-map.json').write_text(json.dumps(mapping,indent=2)+'\n')
for r in results:print(r['number'],r['expected'][:10],'->',r['clean'][:10], 'same tested tree')
