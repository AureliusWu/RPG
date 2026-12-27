# Generates the two Windows applications' shared, original vector badge.
# Run on Windows from the repository root when changing the emblem.
[CmdletBinding()]
param([string]$Preview)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$source=@'
using System;
using System.IO;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Collections.Generic;

public static class BellBadge {
    static Color Ink(string rgb) {return ColorTranslator.FromHtml("#"+rgb);}
    static void Fill(Graphics g, string color, params float[] points) {
        PointF[] p=new PointF[points.Length/2];
        for(int i=0;i<p.Length;i++)p[i]=new PointF(points[2*i],points[2*i+1]);
        using(var brush=new SolidBrush(Ink(color)))g.FillPolygon(brush,p);
    }
    static void Arc(Graphics g, string rgb,float width,float pad,float start,float span){
        using(var pen=new Pen(Ink(rgb),width))g.DrawArc(pen,pad,pad,256-2*pad,256-2*pad,start,span);
    }
    static Bitmap Draw(int size) {
        bool fine=size>=40;
        var big=new Bitmap(1024,1024,PixelFormat.Format32bppArgb);
        using(var g=Graphics.FromImage(big)){
            g.Clear(Color.Transparent);g.SmoothingMode=SmoothingMode.AntiAlias;
            g.ScaleTransform(4,4);
            using(var sky=new LinearGradientBrush(new Rectangle(0,0,256,256),Ink("1D5356"),Ink("06111E"),65f))
                g.FillEllipse(sky,3,3,250,250);
            Arc(g,"08171C",5,4,0,360);
            Arc(g,"EFB867",fine?3:5,10,-81,342);
            if(fine){
                Arc(g,"496E6B",1.5f,17,63,225);
                Arc(g,"537E79",2,17,-32,48);
                for(int i=0;i<12;i++){
                    float t=(float)(Math.PI*i/6);
                    float x=128+(float)Math.Sin(t)*115,y=128-(float)Math.Cos(t)*115;
                    Fill(g,"FFF0BA",x-3,y,x,y-4,x+3,y,x,y+4);
                }
            }
            var state=g.Save();
            g.TranslateTransform(128,128);
            g.RotateTransform(-11);
            g.TranslateTransform(-128,-128);
            // The pennant and its folded tail hang from the yoke.
            Fill(g,"8D2527",126,49,169,46,201,36,242,44,230,62,200,67,173,58,128,63);
            Fill(g,"FD4926",125,50,161,44,201,26,252,31,227,46,241,52,205,49,160,59);
            Fill(g,"FF9760",158,46,200,26,240,30,199,34);
            Fill(g,"CE311D",163,56,203,36,229,43,206,49);
            Fill(g,"F43E20",165,56,207,57,229,73,209,70,187,61);
            Fill(g,"061722",103,60,104,39,118,24,138,24,153,39,153,60);
            Fill(g,"FFD381",110,63,110,41,121,31,135,31,146,41,146,62);
            Fill(g,"2F4442",119,55,119,44,125,39,132,39,138,44,138,55);
            // Flared bell, facets, and dark lip.
            Fill(g,"051623",40,163,63,137,77,80,103,51,153,51,179,78,193,138,215,160,216,180,145,188,47,179);
            Fill(g,"DE893A",49,162,70,139,84,83,106,58,150,58,172,82,187,140,208,162);
            Fill(g,"FFCE73",49,162,72,138,85,83,109,58,130,58,111,151);
            Fill(g,"FFF3B1",52,159,72,138,85,83,109,58,120,58,101,84,87,136);
            Fill(g,"AB5023",151,60,171,83,187,139,207,161,178,155,163,126);
            Fill(g,"FBB44B",118,84,130,59,149,60,161,144,117,142);
            Fill(g,"FFDD8D",80,90,90,76,165,76,174,90,145,86,109,86);
            Fill(g,"8C411B",80,93,109,89,147,89,175,93,146,94,105,94);
            Fill(g,"FFECAA",70,137,102,131,163,131,189,138,151,137,100,137);
            Fill(g,"824125",66,145,102,140,163,140,193,146,157,145,103,144);
            Fill(g,"FFDC7A",47,162,77,154,114,150,158,151,209,162,210,170,165,177,96,177,47,170);
            Fill(g,"552C1B",53,166,91,159,145,157,191,163,205,168,161,174,88,173);
            Fill(g,"9F461D",111,162,147,162,143,180,131,194,118,189);
            Fill(g,"FFCA68",112,162,139,162,136,183,127,190,119,184);
            // Diamond-shaped fissure and the vanishing spark.
            Fill(g,"592D23",139,80,126,104,138,102,119,132,124,112,113,115);
            if(fine){
                Fill(g,"FFF4B4",122,110,126,101,129,109,125,116);
                Fill(g,"FFFADB",84,112,88,133,98,138,88,140,82,155,81,142,68,141,80,135);
            }
            g.Restore(state);
            Fill(g,"088484",11,158,54,184,86,189,123,207,171,197,225,169,246,171,211,204,162,228,95,230,42,209);
            Fill(g,"8FFBE3",17,170,54,184,80,186,132,207,83,199,49,199);
            Fill(g,"4FDFCE",61,206,106,208,172,193,220,169,240,167,214,183,189,203,142,218,102,218);
            Fill(g,"DBFAE5",122,206,170,193,218,169,241,167,202,185,173,203);
            Fill(g,"092A37",62,219,106,224,157,216,198,207,157,232,121,238,90,231);
            if(fine){
                Fill(g,"FCDA82",47,80,51,90,59,93,51,97,47,106,43,97,34,93,43,90);
                Fill(g,"F8A448",206,113,210,121,219,125,210,128,206,139,202,129,194,125,202,122);
            }
        }
        var bitmap=new Bitmap(size,size,PixelFormat.Format32bppArgb);
        using(var g=Graphics.FromImage(bitmap)){
            g.CompositingMode=CompositingMode.SourceCopy;
            g.InterpolationMode=InterpolationMode.HighQualityBicubic;
            g.PixelOffsetMode=PixelOffsetMode.HighQuality;
            g.DrawImage(big,0,0,size,size);
        }
        big.Dispose();return bitmap;
    }
    static byte[] Dib(Bitmap b){
        int n=b.Width;
        using(var data=new MemoryStream())
        using(var w=new BinaryWriter(data)){
            w.Write(40);w.Write(n);w.Write(n*2);w.Write((short)1);w.Write((short)32);
            w.Write(0);w.Write(n*n*4);for(int i=0;i<4;i++)w.Write(0);
            int stride=((n+31)/32)*4;
            byte[] mask=new byte[stride*n];
            for(int y=0;y<n;y++)for(int x=0;x<n;x++){
                var c=b.GetPixel(x,n-1-y);
                w.Write(c.ToArgb());
                if(c.A<8)mask[y*stride+x/8]|=(byte)(128>>(x%8));
            }
            w.Write(mask);return data.ToArray();
        }
    }
    public static void Save(string dest,string preview){
        int[] sizes={16,20,24,32,40,48,64,96,128,256};
        var images=new List<byte[]>();
        foreach(int n in sizes)using(var bitmap=Draw(n)){
           images.Add(Dib(bitmap));
           if(!String.IsNullOrEmpty(preview)&&n==256)bitmap.Save(preview,ImageFormat.Png);
        }
        using(var w=new BinaryWriter(File.Create(dest))){
            int offset=6+16*sizes.Length;
            w.Write((short)0);w.Write((short)1);w.Write((short)sizes.Length);
            for(int i=0;i<sizes.Length;i++){
                int n=sizes[i]%256;
                w.Write((byte)n);w.Write((byte)n);w.Write((short)0);w.Write((short)1);w.Write((short)32);
                w.Write(images[i].Length);w.Write(offset);offset+=images[i].Length;
            }
            foreach(var image in images)w.Write(image);
        }
    }
}
'@
if ($PSVersionTable.PSEdition -eq 'Core') {
    Add-Type -TypeDefinition $source -ReferencedAssemblies System.Drawing.Common,System.Drawing.Primitives,System.ComponentModel.Primitives,System.Collections,System.Drawing,System.Private.Windows.Core,System.Private.Windows.GdiPlus
} else {
    Add-Type -TypeDefinition $source -ReferencedAssemblies System.Drawing
}
$target=New-Item -ItemType Directory -Force -Path (Join-Path (Split-Path $PSScriptRoot) 'Build\Windows')
[BellBadge]::Save((Join-Path $target.FullName 'Application.ico'),$Preview)
