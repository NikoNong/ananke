"""Recognize the selected upstream file by contents; both releases identify themselves as 2.9.3/184."""
import hashlib
import json
from pathlib import Path

BASELINE=json.loads((Path(__file__).resolve().parents[1]/'r111/upstream.json').read_bytes())


def original_digest(path):
    with path.open('rb') as stream:
        digest=hashlib.file_digest(stream,'sha256').hexdigest()
    if digest not in (BASELINE['sha256'],BASELINE['previousSHA256']):
        raise ValueError('Unrecognized Purgatory APK')
    return digest


def native_compatibility(origin, previous):
    """Compare every existing mapped load and all bytes before using the older ABI audit."""
    from elftools.elf.elffile import ELFFile
    raw=origin.read_bytes()
    digest=hashlib.sha256(raw).hexdigest()
    new_profile=json.loads((Path(__file__).parent/'new_stock_124_profile.json').read_bytes())
    if digest==new_profile['nativeSHA256']:
        with origin.open('rb') as f:
            elf=ELFFile(f)
            actual=[dict(s.header) for s in elf.iter_segments() if s['p_type']=='PT_LOAD']
            if elf.num_segments()!=new_profile['programHeaders'] or actual!=new_profile['loads']:
                raise ValueError('New stock LOAD profile changed')
        return digest,new_profile['programHeaders'],set(BASELINE['upstreamInstructionChanges'])
    if digest==BASELINE['previousEngineSHA256']:
        return digest,279,set()
    if digest!=BASELINE['engineSHA256']:
        raise ValueError('Unrecognized Purgatory ARM64 game engine')
    old=previous.read_bytes()
    if hashlib.sha256(old).hexdigest()!=BASELINE['previousEngineSHA256']:
        raise ValueError('Missing audited predecessor')
    normalized=bytearray(raw[:len(old)])
    instructions=set(BASELINE['upstreamInstructionChanges'])
    for at,n in [(32,8),(56,2),*((at,4) for at in instructions)]:
        normalized[at:at+n]=old[at:at+n]
    if normalized!=old:
        raise ValueError('Upstream changed more of the audited instructions or data')
    with previous.open('rb') as before,origin.open('rb') as after:
        a=ELFFile(before);b=ELFFile(after)
        loads=lambda elf:[dict(s.header) for s in elf.iter_segments() if s['p_type']=='PT_LOAD']
        first,second=loads(a),loads(b)
        if second[:len(first)]!=first or len(second)!=len(first)+2 or b.num_segments()!=BASELINE['engineProgramHeaders']:
            raise ValueError('Upstream replaced a previously audited segment')
    return digest,BASELINE['engineProgramHeaders'],instructions
