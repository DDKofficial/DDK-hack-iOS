from pathlib import Path
import re, hashlib
p = Path('/root/xnu/drivers/gpu/hakios.adreno.c')
s = p.read_text()
for name,want in [('rb_nc_mode_cntl',0x816),('tpl1_nc_mode_cntl',6),('sp_nc_mode_cntl',0x26),('uche_mode_cntl',0x600000)]:
    m=re.search(r'put\(&gpu, "'+name+r'", GPU_WORD\(0x[0-9a-f]+\),\s*([^;]+)\);',s)
    assert m, name
    expr=m.group(1).replace('u','')
    assert re.fullmatch(r'[0-9a-fx\s<|()]+',expr),expr
    value=eval(expr,{'__builtins__':{}},{})
    assert value==want,(name,expr,hex(value),hex(want))
    print('SOURCE_REGISTER_OK',name,hex(value))
for a,b in [(p,Path('/root/xnu/xnu-src/xnu-8796.121.2/bsd/dev/hakios.adreno.c')),(Path('/root/xnu/drivers/gpu/hakios.gpu.cpp'),Path('/root/xnu/xnu-src/xnu-8796.121.2/iokit/Kernel/hakios.gpu.cpp'))]:
    assert a.read_bytes()==b.read_bytes(),str(b)
    print('SOURCE_SYNC_OK',a.name,hashlib.sha256(a.read_bytes()).hexdigest())
assert '#define GPU_CHIP_ID             0x06060001ull' in s
print('KERNEL_SHA256',hashlib.sha256(Path('/root/xnu/hakios-kernel').read_bytes()).hexdigest())
