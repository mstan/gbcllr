"""Internal app data preparation. The player selects only the original cartridge."""
from pathlib import Path
import argparse
import hashlib
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))

from native_data_registry import KINDS, prepare

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--kind',required=True,choices=KINDS)
    parser.add_argument('--original',type=Path,required=True)
    parser.add_argument('--resources',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--source',type=Path)
    args=parser.parse_args()
    try:prepare(args.kind,args.original,args.resources,args.output,args.source)
    except (ValueError,OSError) as error:print(str(error),file=sys.stderr);sys.exit(1)
