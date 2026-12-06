"""Attribute Linux package contents using their actual build-host package owners."""
from pathlib import Path
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys

import static_notices
from windows_notices import archive_members, FONT_SUFFIXES, IMAGE_SUFFIXES

ENGINE=Path(__file__).resolve().parents[1]
NOTICES=ENGINE/'tools/notices'


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


class InstalledPackages:
    def __init__(self):
        if not sys.platform.startswith('linux'):
            raise ValueError('Linux redistribution attribution must run on the Linux build host')
        self.manager='pacman' if shutil.which('pacman') else 'dpkg-query' if shutil.which('dpkg-query') else None
        if not self.manager:
            raise ValueError('Linux runtime notices require the build host package database (pacman or dpkg-query)')
        self.cache={};self.file_owners={}

    def run(self,*args,check=True):
        result=subprocess.run(args,capture_output=True,text=True,env={**os.environ,'LC_ALL':'C'})
        if check and result.returncode:
            raise ValueError('Cannot read Linux package ownership: '+result.stderr.strip())
        return result

    def owner(self,path):
        original=Path(path);path=original.resolve()
        if path in self.file_owners:return self.cache[self.file_owners[path]]
        if self.manager=='pacman':
            name=self.run('pacman','-Qoq',str(path)).stdout.strip()
        else:
            name=''
            for query in dict.fromkeys((str(original),str(path),'*/'+path.name)):
                result=self.run('dpkg-query','-S',query,check=False)
                for line in result.stdout.splitlines():
                    package,separator,filename=line.partition(': /')
                    if separator and Path('/'+filename).resolve()==path:
                        name=package;break
                if name:break
        if not name or '\n' in name:
            raise ValueError('No unambiguous installed package owns '+path.name)
        if name not in self.cache:
            if self.manager=='pacman':
                info=dict(re.findall(r'^([^:\n]+?)\s*:\s*(.*)$',self.run('pacman','-Qi',name).stdout,re.MULTILINE))
                files=self.run('pacman','-Qlq',name).stdout.splitlines()
                record={'name':name,'version':info.get('Version',''),'license':info.get('Licenses',''),
                        'source':name,'url':info.get('URL','')}
            else:
                fields=self.run('dpkg-query','-W','-f=${Version}\t${Homepage}\t${source:Package}\t${source:Version}',name).stdout.split('\t')
                version,url,source,source_version=(fields+['']*4)[:4]
                files=self.run('dpkg-query','-L',name).stdout.splitlines()
                record={'name':name,'version':version,'license':'See the package copyright text',
                        'source':(source or name)+' '+(source_version or version),'url':url}
            candidates=[Path(item) for item in files if '/share/' in item and
                any(word in Path(item).name.upper() for word in ('COPYRIGHT','COPYING','LICENSE','LICENCE','EXCEPTION'))]
            candidates.append(Path('/usr/share/doc')/name.split(':')[0]/'copyright')
            texts=[]
            for candidate in candidates:
                if candidate.is_file() and not candidate.name.endswith('.gz') and candidate.resolve() not in texts:
                    texts.append(candidate.resolve())
            # Arch packages may refer to common licences instead of carrying a duplicate.
            if self.manager=='pacman':
                for license_id in record['license'].split():
                    common=Path('/usr/share/licenses/common')/license_id/'license.txt'
                    if common.is_file() and common.resolve() not in texts:texts.append(common.resolve())
            if not texts:
                # Minimal distributions may omit documentation. Such an exact
                # package/version needs an explicitly recorded upstream text.
                catalog_path=NOTICES/'linux/SOURCES.json'
                catalog=json.loads(catalog_path.read_text(encoding='utf-8')) if catalog_path.is_file() else {}
                entry=catalog.get('packages',{}).get(name+'@'+record['version'])
                if entry:
                    for item in entry['notices']:
                        source=(catalog_path.parent/item['file']).resolve()
                        if not source.is_relative_to(catalog_path.parent.resolve()) or not source.is_file() or digest(source)!=item['sha256']:
                            raise ValueError('Recorded Linux upstream notice differs for '+name)
                        texts.append(source)
            if not texts:
                raise ValueError('No installed redistribution notice is available for '+name)
            self.cache[name]=(record,texts)
            for item in files:
                if item.startswith('/'):self.file_owners[Path(item).resolve()]=name
        return self.cache[name]


def stage_notices(stage,cache,*,programs,origins=None,engine=ENGINE):
    stage=Path(stage).resolve();destination=stage/'licenses/linux'
    programs=tuple(programs)
    if not programs or len(programs)!=len(set(programs)) or any(
            Path(name).name!=name or name in ('.','..') or '\\' in name for name in programs):
        raise ValueError('Linux attribution requires explicit program filenames at the package root')
    database=InstalledPackages();origins=origins or {}
    assets=json.loads((NOTICES/'assets.json').read_text(encoding='utf-8'))
    catalog=static_notices.load_catalog();rows=[];records={};texts={}
    ui_artwork={digest(p) for p in (Path(engine)/'third_party/recomp-ui/assets').rglob('*')
                if p.is_file() and p.suffix.lower() in IMAGE_SUFFIXES}

    def notice(source,name,expected=None):
        source=Path(source)
        if not source.is_file() or expected and digest(source)!=expected:
            raise ValueError('Refusing packaging, Linux notice differs: '+name)
        if name in texts and digest(texts[name])!=digest(source):
            raise ValueError('Conflicting Linux notice: '+name)
        texts[name]=source;return name

    def package(component,original):
        meta,files=database.owner(original);names=[]
        safe=re.sub(r'[^A-Za-z0-9_.-]','_',meta['name'])
        for file in files:
            names.append(notice(file,'packages/'+safe+'/'+digest(file)[:12]+'-'+file.name))
        rows.append({'component':component,**meta,'notices':names})
        return names

    for path in sorted(stage.rglob('*')):
        if not path.is_file() or path.is_relative_to(destination):continue
        if path.is_symlink():raise ValueError('Linked Linux runtime file: '+path.name)
        relative=path.relative_to(stage).as_posix();data=path.read_bytes();suffix=path.suffix.lower()
        if data[:2]==b'MZ':raise ValueError('A Windows binary cannot ship in a Linux package: '+relative)
        if relative in programs:
            components=[]
            for name,entry,evidence in static_notices.third_party(data,relative,engine,catalog,
                    image_format='elf',program_key='gbcllr-run.exe'):
                names=[]
                for item in entry['notices']:
                    if 'file' in item:
                        meta=catalog['texts'][item['file']]
                        names.append(notice(NOTICES/'static'/item['file'],'static/'+item['file'],meta['sha256']))
                    else:
                        target=stage/item['staged']
                        if not target.is_file() or 'sha256_lf' in item and static_notices.lf_sha256(target)!=item['sha256_lf']:
                            raise ValueError('Refusing packaging, staged Linux static notice differs: '+item['staged'])
                        names.append('../../'+item['staged'])
                components.append({'name':name,'evidence':evidence,'notices':names})
                rows.append({'component':relative+' (static: '+name+')','name':name,'version':entry['version'],
                             'license':entry['license'],'source':entry['url'],'url':entry['url'],'notices':names})
            # GCC's compiled runtime/header code retains its exception notice.
            compiler=cache.get('CMAKE_CXX_COMPILER') or cache.get('CMAKE_C_COMPILER')
            if not compiler:raise ValueError('Linux attribution requires the recorded compiler')
            for library in ('libgcc.a','libstdc++.a'):
                linked=subprocess.run([compiler,'-print-file-name='+library],capture_output=True,text=True,check=True).stdout.strip()
                if not Path(linked).is_file():raise ValueError('Cannot locate the compiler redistribution notice for '+library)
                package(relative+' (compiler: '+library+')',Path(linked))
            records[relative]={'sha256':hashlib.sha256(data).hexdigest(),'components':components}
        elif data[:4]==b'\x7fELF' or relative.startswith('native-data/python/'):
            original=origins.get(relative)
            if original:
                source=Path(original)
                if not source.is_file() or digest(source)!=digest(path):raise ValueError('Copied Linux runtime differs: '+relative)
                package(relative,source)
            elif data[:4]==b'\x7fELF':
                raise ValueError('No recorded package origin for Linux runtime: '+relative)
        elif suffix=='.zip' or data[:4]==b'PK\x03\x04':
            for member,inner in archive_members(data,relative):
                if inner[:4]==b'\x7fELF' or inner[:2]==b'MZ':raise ValueError('Unattributed native archive member: '+relative+'!'+member)
        elif suffix in FONT_SUFFIXES or suffix in IMAGE_SUFFIXES:
            checksum=hashlib.sha256(data).hexdigest()
            entry=assets['fonts' if suffix in FONT_SUFFIXES else 'images'].get(path.name)
            if entry and entry['sha256']==checksum:
                for name in entry['texts']:notice(NOTICES/name,'assets/'+name,assets['texts'][name]['sha256'])
                rows.append({'component':relative,'name':entry['family'],'license':'See asset notices'})
            elif suffix in IMAGE_SUFFIXES and (checksum in ui_artwork or relative.startswith('assets/boxart/')):
                rows.append({'component':relative,'name':'recomp-ui artwork' if checksum in ui_artwork else 'title cover art',
                             'license':'MIT (licenses/recomp-ui.txt)' if checksum in ui_artwork else 'credited cover art'})
            else:raise ValueError('Unattributed Linux asset: '+relative)
    if set(programs)!=records.keys():raise ValueError('A configured Linux program was not scanned')
    destination.mkdir(parents=True,exist_ok=True)
    for name,source in texts.items():
        target=destination/name;target.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(source,target)
    (destination/'packages.json').write_text(json.dumps(rows,indent=2)+'\n',encoding='utf-8')
    (destination/'static-code.json').write_text(json.dumps(records,indent=2)+'\n',encoding='utf-8')
    (destination/'README.txt').write_text('Bundled Linux code, Python files, fonts and images are attributed in packages.json.\n'
        'Package names, exact versions and source-package identities come from the build host package database.\n'
        'Corresponding source is available through that distribution\'s source-package repositories.\n'
        'Static third-party sources and their licence texts are recorded in static-code.json.\n',encoding='utf-8')
    return rows
