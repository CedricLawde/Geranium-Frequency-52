#include <stdexcept>
void routingTests(){
    auto require=[](bool ok){if(!ok)throw std::runtime_error("Routing regression");};
    std::unique_ptr<AudioProcessor> p(createPluginFilter());
    auto set=[&](int i,float v){p->getParameters()[i]->setValueNotifyingHost(v);};
    require(p->getParameters()[13]->getValue()==0 && p->getParameters()[14]->getValue()==1);
    auto run=[&](int mode,float link,float balance,float sr,bool mono=false){
        set(13,mode/3.f);set(14,link);
        p->prepareToPlay(sr,251);
        AudioBuffer<float>b(mono?1:2,251);MidiBuffer midi;
        double power=0;
        for(int n=0;n<240;n++){
            for(int i=0;i<251;i++){
                float x=.25*sin(2*MathConstants<double>::pi*3173*(251*n+i)/sr);
                b.setSample(0,i,x);
                if(!mono)b.setSample(1,i,balance*x);
            }
            p->processBlock(b,midi);
            for(int i=0;i<251;i++){
                float l=b.getSample(0,i),r=mono?l:b.getSample(1,i);
                require(std::isfinite(l+r));
                if(mode==3)require(fabs(l-r)<1e-6);
                if(mode==0&&link==1&&!mono)require(fabs(l*balance-r)<2e-6);
                if(mode==2&&balance==-1)require(fabs(l+r)<1e-6);
                if(n>160)power+=r*r;
            }
        }
        return power;
    };
    for(float sr:{44100,48000,96000}){
        double shared=run(0,1,.0001f,sr),partial=run(0,.5f,.0001f,sr);
        double separate=run(0,0,.0001f,sr);
        require(shared<partial && partial<separate);
        require(fabs(run(1,1,.0001f,sr)-separate)<1e-10);
        require(run(3,1,-1,sr)==0);
        require(run(2,1,-1,sr)>0);
        require(run(3,1,1,sr,true)>0);
        printf("Routing and 0/50/100 link OK at %.0f Hz\n",sr);
    }
}
