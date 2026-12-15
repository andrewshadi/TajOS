#!/usr/bin/env python3
"""Create a dedicated TajFS image, never overwrite an existing file."""
import sys
from pathlib import Path
p = Path(sys.argv[1] if len(sys.argv)>1 else 'TajData.img')
with p.open('xb') as f:
    f.write(b'TJSD\x01\x0c')
    f.truncate(2048*512)
print(f'Created {p} (1 MiB).')
