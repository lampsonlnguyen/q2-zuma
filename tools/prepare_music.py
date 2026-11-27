#!/usr/bin/env python3
"""Prepare optional music from your own IPG; never distributes game assets."""
import argparse
import pathlib
import subprocess
import zipfile
p=argparse.ArgumentParser()
p.add_argument("ipg",type=pathlib.Path)
p.add_argument("card",type=pathlib.Path,help="Path to .zuma folder")
args=p.parse_args()
out=args.card/"music"
out.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(args.ipg) as z:
    for name in ("m1","m2","m4","m5","m6"):
        target=out/(name+".pcm")
        data=subprocess.run(["ffmpeg","-v","error","-i","pipe:0","-f","u8","-ac","1","-ar","22050","pipe:1"],input=z.read(name+".m4a"),capture_output=True,check=True).stdout
        if not 0<len(data)<5*1024*1024:
            raise ValueError(f"{name}: invalid PCM length {len(data)}")
        target.write_bytes(data)
        print(target,len(data))
