#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""CPU asphalt source mip chain; optional exact PNG -> raw Pillow test bridge."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
assert 'formeworldasphaltmips.h' in (VIEW/'CMakeLists.txt').read_text()
p=argparse.ArgumentParser();p.add_argument('--asphalt-dir',type=Path);args=p.parse_args()
fixture=r'''
#include "formeworldasphaltmips.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace ForMeWorldAsphaltMips;
Input input(const std::vector<std::uint8_t>& base,const std::vector<std::uint8_t>& normals,const std::vector<std::uint8_t>& rough)
{
    return {Asphalt::MATERIAL_ID,Asphalt::MANIFEST_SHA,BASE_PNG_SHA,NORMAL_PNG_SHA,ROUGHNESS_PNG_SHA,SIDE,SIDE,base,normals,rough};
}
void checkShape(const Chain& chain)
{
    assert(!chain.runtimeReady() && chain.levels.size()==LEVEL_COUNT);
    std::size_t side=SIDE,total=0;
    for (const auto& level:chain.levels)
    {
        assert(level.width==side && level.height==side && level.base_srgb.size()==3*side*side &&
            level.normal_gl.size()==3*side*side && level.roughness_linear.size()==side*side);
        total+=level.base_srgb.size()+level.normal_gl.size()+level.roughness_linear.size();
        side=std::max<std::size_t>(1,side/2);
    }
    assert(total==MAX_OUTPUT_BYTES);
}
std::vector<std::uint8_t> read(const char* path)
{
    std::ifstream in(path,std::ios::binary);assert(in);
    return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
}
void write(std::ofstream& out,const std::vector<std::uint8_t>& pixels)
{
    out.write(reinterpret_cast<const char*>(pixels.data()),static_cast<std::streamsize>(pixels.size()));assert(out);
}
int main(int argc,char** argv)
{
    assert(argc==1 || argc==5);
    {
        std::vector<std::uint8_t> base(3*PIXELS),normal(3*PIXELS),rough(PIXELS);
        for (std::size_t i=0;i<PIXELS;++i)
        {
            const bool bright=i%2;const std::uint8_t value=bright?255:0;
            for (std::size_t k=0;k<3;++k) base[3*i+k]=value;
            normal[3*i]=bright?204:51;normal[3*i+1]=128;normal[3*i+2]=230;rough[i]=value;
        }
        const auto src=input(base,normal,rough);auto chain=build(src,Asphalt::MANIFEST_SHA);assert(chain);checkShape(*chain);
        assert(chain->levels[0].base_srgb==base && chain->levels[0].normal_gl==normal && chain->levels[0].roughness_linear==rough);
        for (std::size_t i=1;i<chain->levels.size();++i)
        {
            const auto& level=chain->levels[i];
            assert(level.base_srgb.front()==188 && level.roughness_linear.front()==128 &&
                level.normal_gl[0]>=127 && level.normal_gl[0]<=128 && level.normal_gl[1]==128 && level.normal_gl[2]==255);
        }
        Asphalt::Packet road{};road.material_id=Asphalt::MATERIAL_ID;road.material_manifest_path=Asphalt::MANIFEST_PATH;
        road.source_material_manifest_sha256=Asphalt::MANIFEST_SHA;assert(matchesMaterial(*chain,road));
        chain->levels[1].width++;assert(!matchesMaterial(*chain,road));chain->levels[1].width--;
        chain->levels.back().roughness_linear.push_back(0);assert(!matchesMaterial(*chain,road));chain->levels.back().roughness_linear.pop_back();
        road.source_material_manifest_sha256="wrong";assert(!matchesMaterial(*chain,road));
        auto bad=src;bad.width=1023;assert(!build(bad,Asphalt::MANIFEST_SHA));
        bad=src;bad.normal_gl={};assert(!build(bad,Asphalt::MANIFEST_SHA));
        bad=src;bad.base_srgb=bad.base_srgb.first(3*PIXELS-1);assert(!build(bad,Asphalt::MANIFEST_SHA));
        bad=src;bad.roughness_png_sha256="wrong";assert(!build(bad,Asphalt::MANIFEST_SHA));
        assert(!build(src,"wrong"));
        normal[0]=normal[1]=normal[2]=128;assert(!build(src,Asphalt::MANIFEST_SHA));
        normal[0]=normal[1]=normal[2]=255;assert(!build(src,Asphalt::MANIFEST_SHA));
        normal[0]=normal[1]=128;normal[2]=0;assert(!build(src,Asphalt::MANIFEST_SHA));
        const auto down=Detail::normalByte({0,0,-1});assert(!down);
        const auto cancel=Detail::normalByte({0,0,0});assert(!cancel);
        std::cout << "PASS synthetic 11 levels, linear-light sRGB 188 vs byte average128, roughness128, GL normal normalization and malformed rejection\n";
    }
    if (argc==5)
    {
        const auto base=read(argv[1]),normal=read(argv[2]),rough=read(argv[3]);
        const auto chain=build(input(base,normal,rough),Asphalt::MANIFEST_SHA);assert(chain);checkShape(*chain);
        assert(chain->levels[0].base_srgb==base && chain->levels[0].normal_gl==normal && chain->levels[0].roughness_linear==rough);
        std::ofstream out(argv[4],std::ios::binary);assert(out);
        for (const auto& level:chain->levels) {write(out,level.base_srgb);write(out,level.normal_gl);write(out,level.roughness_linear);}
        out.close();assert(out);
        std::cout << "PASS actual typed raw 1K mip chain 11 levels / " << MAX_OUTPUT_BYTES << " bytes\n";
    }
}
'''
with tempfile.TemporaryDirectory() as work:
    work=Path(work);cpp=work/'asphalt.cpp';binary=work/'asphalt';cpp.write_text(fixture,encoding='utf-8')
    subprocess.run(['c++','-std=c++20','-O2','-Wall','-Wextra','-Werror','-I',str(VIEW),str(cpp),'-o',str(binary)],check=True)
    if not args.asphalt_dir:
        subprocess.run([str(binary)],check=True)
    else:
        from PIL import Image
        root=args.asphalt_dir
        manifest_bytes=(root/'material.manifest.json').read_bytes()
        assert hashlib.sha256(manifest_bytes).hexdigest()=='0edf6556b27238e48406a61e106887304d40eabcedb2eba04c8ca7b4e488671f'
        manifest=json.loads(manifest_bytes);assert manifest['asset_id']=='FORME-MAT-POLYHAVEN-ASPHALT-01' and manifest['license']=='CC0-1.0'
        pins=(('base_color','base-color-1k.png','RGB','106b286e2b6dcff33e74e1f6ab60c243a2d935c0cd6ee903cf70d7b9c6f600d4'),
              ('normal_gl','normal-gl-1k.png','RGB','72c296befb1c074f48d08da421a5793b3931deca62421069beee250df48fb2c1'),
              ('roughness','roughness-1k.png','L','ba3d14f68c2da963077de404802627aeab600d1a01235d9a3c994a773e2a5bd8'))
        raw=[];paths=[]
        for kind,name,mode,pin in pins:
            record=manifest['maps'][kind]['derivative'];filename=root/name;data=filename.read_bytes()
            assert record['file']==name and record['mode']==mode and record['sha256']==pin==hashlib.sha256(data).hexdigest() and record['size_bytes']==len(data)
            with Image.open(filename) as im:
                assert im.format=='PNG' and im.mode==mode and im.size==(1024,1024);im.load();raw.append(im.tobytes())
            path=work/(kind+'.raw');path.write_bytes(raw[-1]);paths.append(path)
        output=work/'mips.raw';subprocess.run([str(binary),*(str(x) for x in paths),str(output)],check=True)
        data=output.read_bytes();assert len(data)==9786707
        base,normal,rough=raw;offset=0;side=1024;checked=0
        def lin(x):
            x=x/255
            return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
        decode=[lin(i) for i in range(256)]
        def encoded(x):
            x=max(0.,min(1.,x));return math.floor(255*x+.5)
        def srgb(x):return encoded(12.92*x if x<=.0031308 else 1.055*x**(1/2.4)-.055)
        normal_lut={}
        def unit(r,g,b):
            key=(r,g,b)
            if key not in normal_lut:
                v=tuple(2*x/255-1 for x in key);length=math.hypot(*v);assert .98<=length<=1.02 and v[2]>0
                normal_lut[key]=tuple(x/length for x in v)
            return normal_lut[key]
        while True:
            n=side*side;level_base=data[offset:offset+3*n];offset+=3*n
            level_normal=data[offset:offset+3*n];offset+=3*n;level_rough=data[offset:offset+n];offset+=n
            if side==1024:
                assert (level_base,level_normal,level_rough)==(base,normal,rough)
            else:
                block=1024//side;count=block*block
                # Independent direct original source box integration, not the C++ recursive means.
                for x,y in sorted({(0,0),(side//2,side//2),(side-1,side-1)}):
                    sums=[0.,0.,0.];norm=[0.,0.,0.];rs=0
                    for sy in range(y*block,(y+1)*block):
                        for sx in range(x*block,(x+1)*block):
                            i=sy*1024+sx;j=3*i
                            sums[0]+=decode[base[j]];sums[1]+=decode[base[j+1]];sums[2]+=decode[base[j+2]]
                            v=unit(normal[j],normal[j+1],normal[j+2]);norm[0]+=v[0];norm[1]+=v[1];norm[2]+=v[2];rs+=rough[i]
                    ni=math.hypot(*norm);assert ni>0 and norm[2]>0
                    expected_color=[srgb(v/count) for v in sums];expected_normal=[encoded((v/ni+1)/2) for v in norm]
                    i=y*side+x;assert all(abs(level_base[3*i+k]-expected_color[k])<=1 for k in range(3))
                    assert all(abs(level_normal[3*i+k]-expected_normal[k])<=1 for k in range(3))
                    assert level_rough[i]==(2*rs+count)//(2*count)
                    checked+=1
                for i in range(0,len(level_normal),3):
                    v=tuple(2*level_normal[i+k]/255-1 for k in range(3));assert .98<=math.hypot(*v)<=1.02 and v[2]>0
            if side==1:break
            side//=2
        assert offset==len(data)
        print('PASS exact 3 PNG pins and decoded base parity; independent direct box samples at all mips:',checked)
        print('Observed C++ mip bytes:',len(data),'SHA256',hashlib.sha256(data).hexdigest())
