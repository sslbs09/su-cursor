// Generated from sussurro.svg by brand.py.
inline void foxMark(HDC dc,int x,int y,int side,bool light){
    using namespace Gdiplus;
    Color ink=light?Color(0xffb84e70):Color(0xffffbdcc);
    Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);g.TranslateTransform(float(x),float(y));
    g.ScaleTransform(side/128.f,side/128.f);
    {GraphicsPath p;
    p.AddBezier(45,26,48,13,58,5,70,9);
    p.AddBezier(70,9,84,13,86,29,70,43);
    p.AddBezier(70,43,47,76,87,67,91,86);
    p.AddBezier(91,86,95,102,70,119,41,112);
    p.AddBezier(41,112,74,106,87,87,71,82);
    p.AddBezier(71,82,38,73,46,53,66,41);
    p.AddBezier(66,41,78,21,61,11,45,26);
    p.CloseFigure();
    SolidBrush b(ink);g.FillPath(&b,&p);
    }
    {GraphicsPath p;
    p.AddBezier(9,31,19,30,33,33,47,44);
    p.AddBezier(47,44,54,41,60,41,67,41);
    p.AddBezier(67,41,56,46,47,54,40,65);
    p.AddBezier(40,65,40,60,42,54,44,51);
    p.AddBezier(44,51,36,48,26,44,17,43);
    p.AddBezier(17,43,19,56,24,66,31,72);
    p.AddBezier(31,72,21,70,11,61,7,36);
    p.AddBezier(7,36,7,33,7,32,9,31);
    p.CloseFigure();
    SolidBrush b(ink);g.FillPath(&b,&p);
    }
    {GraphicsPath p;
    p.AddBezier(119,31,105,30,92,35,81,44);
    p.AddBezier(81,44,79,44,76,43,73,43);
    p.AddBezier(73,43,81,48,90,57,94,66);
    p.AddBezier(94,66,96,60,92,54,88,51);
    p.AddBezier(88,51,95,48,103,44,111,43);
    p.AddBezier(111,43,109,56,104,66,97,72);
    p.AddBezier(97,72,108,70,118,58,121,36);
    p.AddBezier(121,36,121,33,121,32,119,31);
    p.CloseFigure();
    SolidBrush b(ink);g.FillPath(&b,&p);
    }
    {GraphicsPath p;
    p.AddBezier(44,70,32,78,23,86,16,98);
    p.AddBezier(16,98,36,97,46,93,54,83);
    p.AddBezier(54,83,48,85,42,85,38,84);
    p.CloseFigure();
    SolidBrush b(ink);g.FillPath(&b,&p);
    }
}
