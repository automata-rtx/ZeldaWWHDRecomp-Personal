#!/usr/bin/env python3
"""Fork: put the dev install's decomp source for the packaged pin into DATA/decomp-src/<rev> from the local decomp/
checkout (git archive, unpacked as setup unpacks GitHub's archive), so setup uses it without a download. Run after
tools/fork/build-windows.sh and before tools/fork/setup-dev.sh. Usage: seed-decomp-src.py REPO_ROOT [DEV_DIR]"""
import json,os,subprocess,sys,tempfile
root_repo=sys.argv[1]
dev=sys.argv[2] if len(sys.argv)>2 else (os.environ.get('WWHD_DEV') or 'F:/DevelopmentProjects/WWHD-upstream')
sys.path.insert(0,os.path.join(root_repo,'tools','installer')); import decomp_setup as d
m=json.load(open(os.path.join(dev,'sdk','manifest.json')))
def find(o):
    if isinstance(o,dict):
        if 'tree_sha256' in o and 'revision' in o: return o
        for v in o.values():
            r=find(v)
            if r: return r
    if isinstance(o,list):
        for v in o:
            r=find(v)
            if r: return r
pin=find(m); rev=pin['revision']
root=d.cache_dir(os.path.join(dev,'data'),rev)
if not os.path.isdir(root):
    tmp=tempfile.mkdtemp(); tar=os.path.join(tmp,'src.tar')
    with open(tar,'wb') as f:
        subprocess.run(['git','-c','core.autocrlf=false','-C',os.path.join(root_repo,'decomp'),'archive','--prefix=wwhd-%s/'%rev,'--format=tar',rev,'--']+d.SOURCE_PATHS,stdout=f,check=True)
    d.unpack_source(tar,root+'.tmp'); os.replace(root+'.tmp',root)
ok=d.tree_digest(root)==pin['tree_sha256']
print('pin',rev[:12],'digest ok',ok); sys.exit(0 if ok else 1)
