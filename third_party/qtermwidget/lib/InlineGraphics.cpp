// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#include "InlineGraphics.h"
#include <QBuffer>
#include <QColor>
#include <QImageReader>
#include <array>
#include <zlib.h>

namespace Konsole {
namespace {
bool validSize(int w,int h) {
    return w>0 && h>0 && w<=MaxGraphicDimension && h<=MaxGraphicDimension &&
           qint64(w)*h<=MaxGraphicPixels;
}
int number(const QByteArray& bytes,qsizetype& i) {
    int n=0;
    while(i<bytes.size() && bytes[i]>='0' && bytes[i]<='9') {
        n=qMin(100000,n*10+bytes[i]-'0');++i;
    }
    return n;
}
QList<int> parameters(const QByteArray& bytes,qsizetype& i) {
    QList<int> result{number(bytes,i)};
    while(i<bytes.size() && bytes[i]==';') {
        ++i;
        const int n=number(bytes,i);
        if(result.size()<8)result<<n;
    }
    return result;
}
struct SixelPass {
    int width=0,height=0;
    bool run(const QByteArray& b,QImage* target) {
        std::array<QRgb,256> colors;
        for(int n=0;n<256;++n)colors[n]=qRgb(n,n,n);
        const QRgb base[]={qRgb(0,0,0),qRgb(51,51,204),qRgb(204,33,33),qRgb(51,204,51),
            qRgb(204,51,204),qRgb(51,204,204),qRgb(204,204,51),qRgb(135,135,135),
            qRgb(68,68,68),qRgb(85,85,255),qRgb(255,85,85),qRgb(85,255,85),
            qRgb(255,85,255),qRgb(85,255,255),qRgb(255,255,85),qRgb(255,255,255)};
        for(int n=0;n<16;++n)colors[n]=base[n];
        int x=0,y=0,index=0; qint64 work=0;
        for(qsizetype i=0;i<b.size();) {
            char c=b[i++];int repeat=1;
            if(c=='"') {
                const auto p=parameters(b,i);
                if(p.size()>=4){width=qMax(width,p[2]);height=qMax(height,p[3]);}
                if(width>MaxGraphicDimension || height>MaxGraphicDimension ||
                   qint64(width)*height>MaxGraphicPixels)return false;
                continue;
            }
            if(c=='#') {
                const auto p=parameters(b,i);
                index=qBound(0,p[0],255);
                if(p.size()>=5 && p[1]==2) {
                    colors[index]=qRgb(qBound(0,p[2],100)*255/100,qBound(0,p[3],100)*255/100,qBound(0,p[4],100)*255/100);
                } else if(p.size()>=5 && p[1]==1) {
                    colors[index]=QColor::fromHslF(((qBound(0,p[2],360)+240)%360)/360.,
                        qBound(0,p[4],100)/100.,qBound(0,p[3],100)/100.).rgb();
                }
                continue;
            }
            if(c=='$'){x=0;continue;}
            if(c=='-'){x=0;y+=6;if(y>MaxGraphicDimension)return false;continue;}
            if(c=='!') {
                repeat=number(b,i);
                if(i>=b.size()||repeat<1||repeat>MaxGraphicDimension)return false;
                c=b[i++];
            }
            if(c<'?'||c>'~')continue;
            if(x+repeat>MaxGraphicDimension||y>=MaxGraphicDimension)return false;
            work+=qint64(repeat)*6;
            if(work>64LL*1024*1024)return false;
            const int bits=c-'?';
            width=qMax(width,x+repeat);
            // Keep only the meaningful final raster height unless explicitly declared.
            int bitHeight=0;
            for(int bit=0;bit<6;++bit)if(bits&(1<<bit))bitHeight=bit+1;
            height=qMax(height,y+qMax(1,bitHeight));
            if(!validSize(width,height))return false;
            if(target)for(int bit=0;bit<6;++bit)if((bits&(1<<bit))&&y+bit<target->height()) {
                auto* row=reinterpret_cast<QRgb*>(target->scanLine(y+bit));
                for(int k=x;k<qMin(x+repeat,target->width());++k)row[k]=colors[index];
            }
            x+=repeat;
        }
        return validSize(width,height);
    }
};
}
QImage decodeSixel(const QByteArray& payload) {
    if(payload.isEmpty()||payload.size()>MaxGraphicBytes)return {};
    SixelPass scan;if(!scan.run(payload,nullptr))return {};
    QImage image(scan.width,scan.height,QImage::Format_ARGB32);
    if(image.isNull())return {};
    image.fill(Qt::transparent);
    SixelPass draw;if(!draw.run(payload,&image))return {};
    return image;
}
QImage decodeKitty(const GraphicParams& p,const QByteArray& encoded) {
    if(p.value("t","d")!="d" || encoded.size()>MaxGraphicBytes)return {};
    const auto from=QByteArray::fromBase64Encoding(encoded,QByteArray::AbortOnBase64DecodingErrors);
    if(!from)return {};
    QByteArray bytes=from.decoded;
    const int format=p.value("f","32").toInt();
    if(format==100) {
        if(p.contains("o"))return {};
        QBuffer buffer(&bytes);buffer.open(QIODevice::ReadOnly);
        QImageReader reader(&buffer,"png");
        reader.setDecideFormatFromContent(false);
        const QSize size=reader.size();
        if(!validSize(size.width(),size.height()))return {};
        return reader.read().convertToFormat(QImage::Format_ARGB32);
    }
    if(format!=24&&format!=32)return {};
    const int w=p.value("s").toInt(),h=p.value("v").toInt(),channels=format/8;
    if(!validSize(w,h))return {};
    const int expected=w*h*channels;
    if(p.value("o")=="z") {
        QByteArray expanded(expected,Qt::Uninitialized);uLongf len=expected;
        if(uncompress(reinterpret_cast<Bytef*>(expanded.data()),&len,
                      reinterpret_cast<const Bytef*>(bytes.constData()),bytes.size())!=Z_OK||len!=uLongf(expected))return {};
        bytes=std::move(expanded);
    } else if(p.contains("o"))return {};
    if(bytes.size()!=expected)return {};
    QImage image(reinterpret_cast<const uchar*>(bytes.constData()),w,h,w*channels,
                 format==24?QImage::Format_RGB888:QImage::Format_RGBA8888);
    return image.convertToFormat(QImage::Format_ARGB32);
}
}
