#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
namespace presets {
using namespace juce;
struct Sound {
    const char* name;
    float depth,threshold,attack,release,harmonics,transient,presence,mix,link;
};
constexpr const char* groups[]={"Vocals","Guitars","Bass","Drums","Mix","Mastering"};
constexpr Sound factory[][3]={
    {{"Lead Vocal",5,6,9,125,.78,.62,.75,.9,1},
     {"Soft Sibilants",7,5,2,68,.65,.25,1,.85,1},
     {"Backing Vocals",4,6,17,185,.7,.65,.6,.78,.85}},
    {{"Acoustic Strings",4,7,18,135,.86,.92,.6,.85,1},
     {"Electric Bite",7,5,8,105,.54,.56,1,.9,.85},
     {"Wide Rhythm",5,6,13,160,.6,.76,.82,.8,.65}},
    {{"Fingerstyle",5,6,24,200,.91,.86,.1,.88,1},
     {"Slap Control",7,6,6,85,.72,.68,.68,.85,1},
     {"Driven Bass",8,5,12,145,.76,.5,.5,.82,1}},
    {{"Snare Ring",8,5,14,100,.32,.98,.46,.88,1},
     {"Smooth Overheads",5,6,5,90,.45,.82,.94,.75,.9},
     {"Drum Bus",4,7,22,145,.58,1,.52,.7,1}},
    {{"Mix Bus",3,7,22,200,.82,.88,.48,.75,1},
     {"Dense Arrangement",4,6,16,155,.75,.8,.7,.8,1},
     {"Gentle Glue",2.5,8,30,260,.85,.85,.35,.68,1}},
    {{"Transparent Master",1.8,9,32,260,.9,.94,.42,.65,1},
     {"Bright Master",2.8,7,15,175,.82,.86,.88,.72,1},
     {"Dynamic Master",2.2,8,38,220,.85,1,.55,.78,1}}
};
inline File folder(){
   #if JUCE_WINDOWS
    return File::getSpecialLocation(File::userApplicationDataDirectory)
        .getChildFile("Geranium/Geranium Frequency 52/Presets");
   #else
    return File::getSpecialLocation(File::userHomeDirectory)
        .getChildFile("Library/Audio/Presets/Geranium/Geranium Frequency 52");
   #endif
}
inline void apply(AudioProcessor& p,const Sound* sound){
    auto& params=p.getParameters();
    for(int i=0;i<params.size();++i){
        auto* a=static_cast<RangedAudioParameter*>(params[i]);
        float value=a->getDefaultValue();
        if(sound){
            const auto& s=*sound;
            const float values[]={s.depth,s.threshold,s.attack,s.release,s.harmonics,s.transient,
                                   s.presence,1,1,s.mix,0,0,0,0,s.link};
            if(i<int(std::size(values)))value=a->convertTo0to1(values[i]);
        }
        a->beginChangeGesture();a->setValueNotifyingHost(value);a->endChangeGesture();
    }
}
inline Result save(AudioProcessor& p,File dir,String name,bool replace){
    name=name.trim();
    if(name.isEmpty()||name.startsWithChar('.')||name.length()>60||name.containsAnyOf("/:\\")||
       name!=File::createLegalFileName(name))return Result::fail("Choose a valid name (1-60 characters).");
    auto made=dir.createDirectory();if(made.failed())return made;
    auto file=dir.getChildFile(name+".gf52");
    if(file.exists()&&!replace)return Result::fail("Name already used. Choose a new name or click Replace.");
    MemoryBlock data;p.getStateInformation(data);
    // Keep .gf52 files compatible with 0.3.0. Their identity comes from the filename.
    constexpr size_t bytes=4*(1+15+2*(1025+257));
    if(data.getSize()<bytes)return Result::fail("Invalid preset data.");
    data.setSize(bytes);
    data[0]=2;
    return file.replaceWithData(data.getData(),data.getSize())?Result::ok():Result::fail("Could not write preset.");
}
inline Result load(AudioProcessor& p,File file){
    MemoryBlock block;
    constexpr int count=15, bins=2*(1025+257);
    auto invalid=Result::fail("Unreadable or incompatible preset.");
    if(file.getSize()!=4*(1+count+bins)||!file.loadFileAsData(block))return invalid;
    MemoryInputStream input(block,false);
    if(input.readInt()!=2)return invalid;
    for(int i=0;i<count+bins;i++){
        float x=input.readFloat();
        if(!std::isfinite(x)||x<0||x>(i<count?1.f:24.001f))return invalid;
    }
    for(auto* a:p.getParameters())a->beginChangeGesture();
    p.setStateInformation(block.getData(),int(block.getSize()));
    for(auto* a:p.getParameters())a->endChangeGesture();
    return Result::ok();
}
}
