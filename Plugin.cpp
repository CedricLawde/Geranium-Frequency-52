#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
using namespace juce;
using namespace nacre;
struct Spec {const char* name;float min,max,init;const char* unit;};
constexpr Spec specs[]={
 {"Depth",0,18,6," dB"},{"Threshold",0,22,6," dB"},{"Attack",1,150,15," ms"},{"Release",20,900,180," ms"},
 {"Harmonics",0,1,.6,""},{"Transient",0,1,.75,""},{"Presence",0,1,.5,""},{"Mid",0,1,1,""},{"Side",0,1,1,""},{"Mix",0,1,1,""},{"Reference",0,1,.5,""},{"Learn",0,1,0,""},{"Delta",0,1,0,""}};
struct Processor:AudioProcessor{
    nacre::Channel channels[2];
    RangedAudioParameter* params[Count];
    Processor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo()).withOutput("Output",AudioChannelSet::stereo())){
        int i=0;
        for(auto s:specs){
            ParameterID id{s.name,1};
            if(i>=Learn)params[i]=new AudioParameterBool(id,s.name,false);
            else params[i]=new AudioParameterFloat(id,s.name,NormalisableRange<float>(s.min,s.max,s.max==1?.01f:.1f),s.init,AudioParameterFloatAttributes().withLabel(s.unit));
            addParameter(params[i++]);
        }
        addParameter(params[Mode]=new AudioParameterChoice({"Mode",1},"Mode",{"Stereo","Dual Mono","Mid/Side","Mono"},0));
        addParameter(params[Link]=new AudioParameterFloat({"StereoLink",1},"Stereo Link",NormalisableRange<float>(0,1,.01f),1,
            AudioParameterFloatAttributes().withStringFromValueFunction([](float x,int){return String(roundToInt(x*100))+"%";})
            .withValueFromStringFunction([](const String& s){return s.getFloatValue()/100;})));
        for(int j=0;j<Count;j++)selection.reference[j]=params[j]->getValue();
        setLatencySamples(latency);
    }
    bool isBusesLayoutSupported(const BusesLayout& l)const override{
        auto a=l.getMainInputChannelSet();
        return a==l.getMainOutputChannelSet()&&(a==AudioChannelSet::mono()||a==AudioChannelSet::stereo());
    }
    float dry[2][latency]{},fade=1,width=1,rate=48000;
    int routing=-1,cursor=0,warm=0;
    SmoothedValue<float> mix,listen,link;
    void prepareToPlay(double sr,int)override{
        rate=float(sr);routing=-1;cursor=warm=0;fade=1;
        for(auto& d:dry)std::fill_n(d,latency,0);
        for(auto& c:channels)c.reset(rate);
        for(auto* v:{&mix,&listen,&link})v->reset(sr,.012);
    }
    void releaseResources()override{}
    void processBlock(AudioBuffer<float>& b,MidiBuffer&)override{
        ScopedNoDenormals guard;
        Settings p;
        for(int i=0;i<Count;i++)p[i]=params[i]->convertFrom0to1(params[i]->getValue());
        auto l=b.getWritePointer(0);
        auto r=b.getNumChannels()>1?b.getWritePointer(1):nullptr;
        int requested=r?roundToInt(p[Mode]):int(Mono);
        float step=1.f/(rate*.008f);
        if(routing<0){
            routing=requested;width=routing==Mono?0:1;
            mix.setCurrentAndTargetValue(p[Mix]);listen.setCurrentAndTargetValue(p[Delta]);
            link.setCurrentAndTargetValue(p[Link]);
        }
        mix.setTargetValue(p[Mix]);listen.setTargetValue(p[Delta]);link.setTargetValue(p[Link]);
        for(int i=0;i<b.getNumSamples();i++){
            // Keep the delayed dry path running during a change of analysis basis.
            if(routing!=requested){
                fade=std::max(0.f,fade-step);
                if(fade==0){
                    routing=requested;warm=latency;
                    for(auto& c:channels)c.reset(rate);
                }
            }else if(warm>0)--warm;
            else fade=std::min(1.f,fade+step);
            width=std::clamp(width+(routing==Mono?-step:step),0.f,1.f);
            float x=l[i],y=r?r[i]:x;
            float a=dry[0][cursor],b0=dry[1][cursor];
            dry[0][cursor]=x;dry[1][cursor]=y;
            bool matrix=routing==MS||routing==Mono;
            channels[0].analyse(matrix?(x+y)*.5f:x,p,routing==MS?p[Mid]:1.f);
            if(routing!=Mono)channels[1].analyse(matrix?(x-y)*.5f:y,p,matrix?p[Side]:1.f);
            float ratio=link.getNextValue();
            if(routing!=Stereo)ratio=0;
            float u=channels[0].take(cursor,channels[1],ratio);
            float v=routing==Mono?0:channels[1].take(cursor,channels[0],ratio);
            float wet=mix.getNextValue(),delta=listen.getNextValue();
            auto output=[&](float clean,float removed){
                return (1-delta)*(clean-wet*fade*removed)+delta*fade*removed;
            };
            float cross=(1-width)*.5f*(b0-a);
            l[i]=output(a+cross,matrix?u+v:u);
            if(r)r[i]=output(b0-cross,matrix?u-v:v);
            cursor=(cursor+1)%latency;
        }
    }
    struct Selection {
        String name="Default";
        bool user=false;
        Settings reference{};
    };
    CriticalSection selectionLock;
    Selection selection;
    Selection currentSelection(){
        const ScopedLock guard(selectionLock);
        return selection;
    }
    void selectPreset(String title,bool user){
        Selection next;
        next.name=title;next.user=user;
        for(int i=0;i<Count;i++)next.reference[i]=params[i]->getValue();
        {const ScopedLock guard(selectionLock);selection=next;}
        updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
    }
    void getStateInformation(MemoryBlock& b)override{
        MemoryOutputStream o(b,false);o.writeInt(3);
        for(auto a:params)o.writeFloat(a->getValue());
        for(auto& c:channels){
            for(auto& x:c.low.profile)o.writeFloat(x.load());
            for(auto& x:c.high.profile)o.writeFloat(x.load());
        }
        auto active=currentSelection();
        o.writeString(active.name);
        o.writeBool(active.user);
        for(float value:active.reference)o.writeFloat(value);
    }
    void setStateInformation(const void* data,int n)override{
        MemoryInputStream in(data,n,false);
        int version=in.readInt();
        int size=version==1?int(Mode):int(Count);
        int base=4*(1+size+2*(1025+257));
        if(version<1||version>3)return;
        if(version<3?n!=base:(n<base+2+4*Count||n>base+1024))return;
        for(int i=0;i<size;i++)params[i]->setValueNotifyingHost(in.readFloat());
        if(version==1){
            params[Mode]->setValueNotifyingHost(params[Mode]->convertTo0to1(MS));
            params[Link]->setValueNotifyingHost(1);
        }
        for(auto& c:channels){
            for(auto& x:c.low.profile)x.store(in.readFloat());
            for(auto& x:c.high.profile)x.store(in.readFloat());
        }
        Selection restored;
        if(version==3){
            restored.name=in.readString();
            restored.user=in.readBool();
            for(auto& value:restored.reference)value=in.readFloat();
        }else{
            restored.name="Custom";
            for(int i=0;i<Count;i++)restored.reference[i]=params[i]->getValue();
        }
        const ScopedLock guard(selectionLock);
        selection=restored;
    }
    const String getName()const override{return "Geranium Frequency 52";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    double getTailLengthSeconds()const override{return latency/44100.;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor;}
#include "Panel.h"
