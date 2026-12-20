#include <juce_audio_processors/juce_audio_processors.h>
#include "Music.h"
#include "Listen.h"
#include <cstdio>
using namespace juce;
#include "RoutingTests.h"
#include "PresetTests.h"
int main(int argc,char** argv){
    ScopedJuceInitialiser_GUI gui; for(int i=1;i<argc;i++){music(argv[i]);if(getenv("AUDITION"))audition(argv[i],i);}
    routingTests();
    std::unique_ptr<AudioProcessor> p(createPluginFilter());
    auto set=[&](int i,float v){p->getParameters()[i]->setValueNotifyingHost(v);};
    auto run=[&](int mode){
        p->prepareToPlay(48000,127);
        AudioBuffer<float>b(2,127);MidiBuffer midi;
        double power=0,base=0;
        for(int n=0;n<800;n++){
            auto sample=[&](int t){return t<0?0.f:float(.2*sin(t*MathConstants<double>::twoPi*3000/48000));};
            for(int i=0;i<127;i++){
                float x=sample(n*127+i);
                if(mode==2)x+=.05f*Random::getSystemRandom().nextFloat()-.025f;
                for(int c=0;c<2;c++)b.setSample(c,i,x);
            }
            p->processBlock(b,midi);
            for(int i=0;i<127;i++){
                float y=b.getSample(0,i),x=sample(n*127+i-2048);
                if(!std::isfinite(y)||(!mode&&std::abs(y-x)>1e-6f))std::abort();
                if(n>500){power+=y*y;base+=x*x;}
            }
        }
        return 10*log10(power/base);
    };
    set(9,0);run(0);set(9,1);
    auto a=run(1);printf("Dry null OK. Tone %.2f dB\n",a);
    if(!(a<-2))return 1;
    set(10,.65f);set(11,1);run(1);set(11,0);
    MemoryBlock state;p->getStateInformation(state);set(0,0);p->setStateInformation(state.getData(),state.getSize());
    auto b=run(1);printf("Learned tone %.2f dB\n",b);
    if(!(b>a && b<0))return 2;
    presetTests(*p);
    if(getenv("PREVIEW")){
        std::unique_ptr<AudioProcessorEditor> editor(p->createEditor());
        run(2);Thread::sleep(70);Timer::callPendingTimersSynchronously();
        auto snapshot=[&](String file){
            auto im=editor->createComponentSnapshot(editor->getLocalBounds());
            FileOutputStream stream(File::getCurrentWorkingDirectory().getChildFile(file+".png"));
            stream.setPosition(0);stream.truncate();PNGImageFormat().writeImageToStream(im,stream);
        };
        auto click=[&](String text){
            for(auto* c:editor->getChildren())
                if(auto* btn=dynamic_cast<TextButton*>(c))
                    if(btn->getButtonText()==text && btn->isVisible() && btn->isEnabled()){
                        btn->onClick();return;
                    }
            throw std::runtime_error("Missing navigation button");
        };
        click("Next preset");click("Next preset");click("Previous preset");
        click("Lead Vocal");click("BACK TO CONTROLS");
        set(0,.8f);
        MemoryBlock saved;p->getStateInformation(saved);
        click("Next preset");
        p->setStateInformation(saved.getData(),int(saved.getSize()));
        Thread::sleep(70);Timer::callPendingTimersSynchronously();
        click("Lead Vocal *");click("BACK TO CONTROLS");
        click("Next preset");click("Previous preset");
        run(2);Thread::sleep(70);Timer::callPendingTimersSynchronously();
        MemoryBlock before,after;p->getStateInformation(before);
        snapshot("Geranium");click("Lead Vocal");snapshot("Presets");click("BACK TO CONTROLS");click("HELP");snapshot("Help");
        click("ABOUT");snapshot("About");click("BACK TO CONTROLS");
        click("HELP");click("BACK TO CONTROLS");
        p->getStateInformation(after);
        if(before!=after)return 3;
        printf("Help and About navigation preserved state\n");
    }
}
