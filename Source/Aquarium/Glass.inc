  // The bare tank has a rear pane, a glancing meniscus and a shallow
  // bottom pane. The floor borrows only a broken line of pigment from
  // the fish that was just resolved, never another fish silhouette.
  void glass(){
    double xFall[W],drift[W],surface[W],spark[W];
    const double t=m.time;
    for(int i=0;i<W;i++){
      const double x=(i+.5)/W;
      xFall[i]=clip(1.-sq((x-.475)*1.8));
      drift[i]=.53*sin(29*x+.67*t)+.28*sin(56*x-1.04*t)+.19*cos(108*x+t*.57);
      surface[i]=.048+.0041*sin(22*x-.69*t)+.0023*drift[i];
      spark[i]=.5+.5*sin(68*x-.87*t);
    }
    for(int j=0;j<H;j++){
      const double y=(j+.5)/H;
      const double veil=arcLight(y-.048,.742);
      const double ceiling=clip(1.-y*5.);
      const double screen=fade(.08,.80,y);
      const double flicker=sin(j*19.21+t*.79),ripple=sin(j*.73+t*.51);
      const double lit=fade(.836,.99,y);
      for(int i=0,k=j*W;i<W;i++,k++){
        if(occupied[k])continue;
        const double x=(i+.5)/W;
        const double grain=grainAt(k+73);
        const double fall=xFall[i];
        const double seam=.807+.014*sq((x-.5)*2.);
        const double depth=y-seam;
        const double b=(.61+.39*fall)*(.92-.39*screen);
        int ch=grain>.994 ? code('.') : code(' ');
        Vec c=Vec{27,51,65}*b+Vec{26,36,41}*(veil*fall);
        c=c+Vec{12,18,21}*(ceiling*(.48+drift[i]*.25+.22*flicker));
        if(y<.177){
          double h=y-surface[i];
          const double crest=band(h,0,.013)*(.42+.42*fall+.17*drift[i]);
          const double echo=fade(.102,.0,abs(h))*(.52+.23*ripple+.22*drift[i]+.17*grain);
          const double form=.40*crest+echo*(.47+.44*drift[i]+.19*flicker);
          c=c+Vec{76,88,88}*form;
          if(h<-.009)c=c*.54;
          if(crest>.27)ch=code(grain>.48?'=':'~');
          else if(form>.27&&grain>.21)ch=code(grain>.63?'-':'_');
        }else if(depth>-.007){
          const double z=clip(depth/.187);
          const double gleam=band(depth,0,.007);
          c=Vec{17,32,44}*(.71+.43*fall)+Vec{16,23,27}*(.34+.57*fall-.62*lit);
          c=c+Vec{30,39,42}*gleam;
          if(gleam>.35)ch=code(grain>.71?'_':'-');
          else if(grain>.975&&z>.07)ch=code('.');
          if(depth>.006 && z<.98){
            int u=int(i+(.030*W)*z*(.85*drift[i]+.49*flicker));
            int v=int(H*(seam-2.94*depth+.042*ripple+.023*drift[i]));
            if(u>=0&&u<W&&v>=0&&v<j){
              int src=(u+W*v);
              if(occupied[src]){
                const uint8_t *pix=cells+4*src;
                const double shimmer=clip(.78+.41*flicker+.38*drift[i]+.19*spark[i]);
                c=c+Vec{double(pix[1]),double(pix[2]),double(pix[3])}*(.25*shimmer*fade(.96,.36,z));
                if(shimmer>.39&&grain>.16)ch=code(grain>.58?'~':'-');
              }
            }
          }
        }
        toneCell(k,ch,c,1.);
      }
    }
  }
