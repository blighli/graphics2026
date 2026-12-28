void wire(Vec a,Vec b,double sag,double r,int col=0x29314a){
    auto sample=[&](double t){return a+(b-a)*t-Vec{0,sag*4*t*(1-t),0};};
    int count=sag>0?20:1;
    for(int i=0;i<count;i++){
        Vec p=sample(i/double(count)),q=sample((i+1.)/count);
        Vec axis=norm(q-p),u=norm(cross(axis,abs(axis.z)<.9?Vec{0,0,1}:Vec{1,0,0}))*r,v=cross(axis,u);
        color(col);glBegin(GL_QUADS);
        for(int j=0;j<6;j++){
            auto section=[&](int h){return u*cos(h*pi/3)+v*sin(h*pi/3);};
            Vec x=section(j),y=section(j+1);quad(p+x,p+y,q+y,q+x);
        }glEnd();
    }
}
void house(double x,double y,double z,double scale){
    glPushMatrix();glTranslated(x,y,z);glScaled(scale,scale,scale);
    int c=rnd()>.5?0xe3ceb4:0xdee2ef;
    box(0,.9,0,2.5,1.85,1.9,c);
    int roof=rnd()>.75?0x8b4952:0x344565;
    for(int i:{-1,1}){
        glPushMatrix();glTranslated(0,2.007,i*.545);glRotated(24*i,1,0,0);
        box(0,0,0,2.87,.146,1.32,roof);glPopMatrix();
        for(double h:{.56,1.37}) for(int j:{-1,1}) box(.69*j,h,.963*i,.65,.46,.05,0xffda86,6);
    }glPopMatrix();
}
void bench(double x,double z){
    for(int i:{-1,1}){
        box(x+i*.95,.28,z,.09,.56,.44,0x253049);
        box(x+i*.95,.67,z-.27,.07,.81,.07,0x253049);
    }
    for(int i=0;i<4;i++)box(x,.51,z-.174+i*.126,2.54,.071,.117,0xaf5d38);
    for(int i=0;i<3;i++)box(x,.677+i*.158,z-.215,2.54,.144,.06,0xc5794d);
}
GLuint garden;
void landscape(){
    garden=glGenLists(1);glNewList(garden,GL_COMPILE);
    box(0,-1.36,0,170,.10,170,0xffffff,3);
    // Layered ridges beyond the bay.
    for(int j=0;j<3;j++){
        double r=39+j*16;
        auto ridge=[&](int i,int edge){
            double t=i*pi/320;
            double y=2.+j*2.8+(1.2+j*.5)*sin(6*t+j*3.4)+.79*sin(12*t+j)+.44*sin(35*t+j)+.18*cos(118*t);
            return Vec{(r-edge*6)*sin(t),edge?-1.31:y,(r-edge*6)*cos(t)};
        };
        glBegin(GL_QUADS);
        for(int i=0;i<640;i++){
            color(j==0?0x478391:j==1?0x4b76ac:0x829ed6,7);
            quad(ridge(i,0),ridge(i+1,0),ridge(i+1,1),ridge(i,1));
        }glEnd();
    }
    for(int i=0;i<185;i++){
        double x=rnd(-42,40),z=rnd(-38,-23);
        double y=-1.62+.17*(-23-z)+.58*sin(x*.48);
        if(z>-26 && x<4 && x>-11)continue;
        box(x,y-.65,z,3,1.2,3,0x638474,2);
        house(x,y,z,rnd(.45,1.12));
    }
    box(0,-.39,4,85,.61,21,0x42435c);
    for(int i=-26;i<=26;i++){
        for(int j=0;j<4;j++)box(i*.85,.04,-.12+j*.85,.841,.255,.843,0x9e9bb1);
        box(i*.85,.05,2.97,.839,.281,.29,0xa2a2b8);
        if(i%3==0)box(i*.85,.181,2.37,.04,.02,.48,0xd4ced1);
    }
    for(int j=0;j<9;j++)box(4.76,-.004,3.58+j*.93,3.09,.011,.461,0xe5e1d3,8);
    for(double z:{3.35,10.98})box(0,-.009,z,52,.013,.077,0xffdf9c,8);
    for(int i=-13;i<=13;i++)box(i*3.,-.007,7.55,1.64,.01,.073,0xebdbc2,8);
    for(int i=-5;i<=6;i++){
        double x=i*2.5;
        if(i==2 ||i==-1)continue;
        for(int j:{-1,1})wire({x+j*.63,.18,2.78},{x+j*.63,.86,2.78},0,.042,0xe17932);
        box(x,.862,2.78,1.31,.081,.078,0xf99739);
    }
    bench(-4.47,1.22);
    // A curbside planter and striped traffic bollards.
    for(double x:{-6.97,1.42,3.29}){
        box(x,.36,1.51,.65,.38,.54,0x9c5446);
        box(x,.58,1.51,.73,.095,.61,0xb56a50);
        for(int j=0;j<12;j++){
            Vec at={x+rnd(-.29,.29),rnd(.65,.88),rnd(1.3,1.69)};
            rock(at,{.125,.145,.125},0x9dd678,2,5);
            rock(at+Vec{0,.126,0},{.059,.045,.062},j%2?0xffe999:0xff8098,10,5);
        }
    }
    for(double x:{-3.12,-.89}){
        box(x,.57,1.27,.075,.8,.075,0xed6529);
        box(x,.89,1.27,.079,.109,.079,0xffffff);
    }
    for(int i:{-1,1}){
        double x=i<0?-10.5:8.83;
        tree({x,0,.51},1.22);
        box(x,.21,.62,2.76,.5,2.62,0x5c5364);
        for(int j=0;j<45;j++){
            double u=x+rnd(-1.32,1.32),v=rnd(-.52,1.91);
            rock({u,.56,v},{.33,.29,.31},0xb6d77e,2,6);
            rock({u,.799,v},{.083,.089,.075},0xffaece);
        }
    }
    for(int i=-22;i<23;i++){
        box(i*1.57,.45,-4.81,.072,1.24,.077,0x364059);
        if(abs(i)>7 && i%3==0)tree({i*1.57,.05,-4},rnd(.97,1.42));
    }
    for(double y:{.45,.98})box(0,y,-4.81,72,.055,.063,0x51576a);
    for(int i=-3;i<=3;i++){
        double x=i*14+5.92,z=-1.;
        wire({x,-.15,z},{x,7.51,z},0,.115,0x394059);
        for(double y:{6.29,7.09}){
            box(x,y,z,.1,.079,2.4,0x30364e);
            for(double k:{-1.,0.,1.}){
                box(x,y+.105,z+k,.1,.19,.1,0x7194a4);
                wire({x,y+.204,z+k},{x+14,y+.204,z+k},.65,.012);
            }
        }
        for(int k=0;k<3;k++)wire({x,5.38+k*.14,z},{x+14,5.38+k*.14,z},.41+k*.04,.021);
        box(x,5.8,z+.152,.37,.62,.37,0x545970);
        wire({x,4.89,z},{x,4.89,z+1.9},0,.048);
        box(x,4.81,z+1.89,.27,.11,.59,0xffd383,4);
    }
    for(int i=-7;i<=7;i++){
        house(i*4,0,17,1.55);
        tree({i*4.+.5,0,13},rnd(1.,1.36));
    }
    glEndList();
}
