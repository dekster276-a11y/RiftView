"""Verify game addresses using the upstream BedrockTools signature definitions."""
import re, struct
import sys
from pathlib import Path

game = Path(sys.argv[1]).read_bytes()
source = Path(sys.argv[2]) / 'src/sdk/memory/Signatures.cpp'
expected = {
    'RenderLevel': 0xad69980,
    'TessellatorBegin': 0xa1ed7d0,
    'TessellatorColor': 0xa1edd84,
    'TessellatorVertex': 0xa1ee020,
    'MeshHelpersRenderMeshImmediately2':0xad31764,
    'BlockSourceGetBlock':0xfcc5b6c,
    'ClientInstanceUpdate': 0x90d3aec,
    'ClientInstanceGetLocalPlayer': 0x90d801c,
    'BlockSourceGetDimensionId':0xfcc3468,
}
if game[0x141380a8:0x141380bc].hex() != 'fe42af0577971740c92ff18cd32978ef4287d824':
    sys.exit('Build ID mismatch')
for name, address in expected.items():
    match = re.search(r'SignatureId::'+name+r', "([^"]+)"(?:, (-?\d+))?}', source.read_text())
    pattern, displacement = match.groups()
    anchor = max(pattern.split('?'), key=len).strip()
    delta = pattern[:pattern.index(anchor)].count(' ')
    needle = bytes.fromhex(anchor)
    pos = 0
    hits = []
    while (pos := game.find(needle, pos)) >= 0:
        start = pos - delta
        if all(x == '?' or game[start+i] == int(x,16) for i,x in enumerate(pattern.split())):
            hits.append(start + int(displacement or 0))
        pos += 1
    if hits != [address]:
        sys.exit(f'{name} mismatch {hits}')
    print(name, hex(address))
vt={a:v for a,k,v in struct.iter_unpack('<QQQ',game[0xb19448:0xb19448+0x12a5888])}
for table in (0x13db6d08,0x13dba9a8):
    assert vt[table+0xc8]==0xed02078
    assert vt[table+86*8]==0xf5ad8e0
assert vt[0x13db9ad8+0x6f0]==0xfc5c8a8 and vt[0x13db9ad8+0x6f8]==0xfc5c8c0
for a,b in {
  0xed02078:"ffc303d1fd7b0aa9f95b00f9f85f0ca9",
  0xf585cfc:"fd7bbea9f44f01a9fd030091f30300aa",
  0xfc5c8a8:"fd7bbfa9fd030091000c42f943ee0094",
  0xfc5c8c0:"fd7bbfa9fd030091000c42f936ee0094",
  0xf5ad8e0:"fd7bbda9f65701a9f44f02a9fd030091",
  0xf5adaa0:"494540928a038052291940922821aa9b",
  0xf5933ac:"09a342292a0500113f01086b0a1700b9",
  0xfc3b91c:"080a8052281b00b977000014e003152a"}.items():
    assert game[a:a+16].hex()==b,hex(a)
print("Integrated server and portal timer layout OK")
