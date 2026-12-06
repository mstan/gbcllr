"""Internal app data preparation. The player selects only the original cartridge."""
from pathlib import Path
import argparse
import hashlib
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))

def prepare(kind,original,resources,output,source=None):
    if kind=='yellow-gen2':
        if source is None:raise ValueError('Select the original Crystal cartridge for optional Gen2 species')
        from crystal_species import read_species
        read_species(original,source,resources/'gen1/yellow-species.json',output)
    elif kind=='sml2-dx':
        from sml2_presentation import freeze
        freeze(original,resources/'sml2/sml2dx_v181.gbpatch',output)
    elif kind=='mm5-dx':
        from mm5_dx_data import freeze
        freeze(original,resources/'mm5/mmw5dx_v1_6_2.zip',output.parent,native_output=output)
    elif kind in ('mm1-dx','mm2-dx','mm3-dx','mm4-dx'):
        from argparse import Namespace
        title=int(kind[2])
        if title<3:from mm1_dx_data import freeze
        else:from mm3_dx_data import freeze
        patch=resources/('mm'+str(title))/('mm'+str(title)+'.gbpatch' if title<3 else ('mmw3dx_v1_2b.zip' if title==3 else 'mmw4dx_v1_1.zip'))
        args=Namespace(title=title,output=output.parent,native_output=output)
        setattr(args,'original'+str(title),original);setattr(args,'patch'+str(title),patch)
        freeze(args)
    else:raise ValueError('Unsupported native data provider')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--kind',required=True)
    parser.add_argument('--original',type=Path,required=True)
    parser.add_argument('--resources',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--source',type=Path)
    args=parser.parse_args()
    try:prepare(args.kind,args.original,args.resources,args.output,args.source)
    except (ValueError,OSError) as error:print(str(error),file=sys.stderr);sys.exit(1)
