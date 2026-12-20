#include "Presets.h"
void presetTests(AudioProcessor& source){
    #define require(ok) if(!(ok))throw std::runtime_error(std::to_string(__LINE__));
    auto dir=File::getCurrentWorkingDirectory().getChildFile("build").getChildFile(Uuid().toString());
    auto file=dir.getChildFile(String::fromUTF8("Essai été.gf52"));
    MemoryBlock original,restored;source.getStateInformation(original);
    require(presets::save(source,dir,String::fromUTF8("Essai été"),false).wasOk());
    require(presets::save(source,dir,"../escape",false).failed());
    std::unique_ptr<AudioProcessor> other(createPluginFilter());
    require(presets::save(*other,dir,String::fromUTF8("Essai été"),false).failed());
    require(presets::load(*other,file).wasOk());
    other->getStateInformation(restored);
    require(memcmp(original.getData(),restored.getData(),10320)==0);
    for(auto& group:presets::factory)for(auto& s:group){
        presets::apply(*other,&s);
        auto& params=other->getParameters();
        require(fabs(params[0]->getValue()*18-s.depth)<.01 && params[11]->getValue()==0 && params[12]->getValue()==0);
        other->prepareToPlay(48000,256);
        AudioBuffer<float> block(2,256);MidiBuffer midi;
        for(int j=0;j<90;j++){
            for(int i=0;i<256;i++)for(int ch=0;ch<2;ch++)
                block.setSample(ch,i,.2f*sin(.4*(i+256*j)+ch));
            other->processBlock(block,midi);
            for(int i=0;i<256;i++)for(int ch=0;ch<2;ch++)require(std::isfinite(block.getSample(ch,i)));
        }
    }
    require(presets::save(*other,dir,String::fromUTF8("Essai été"),true).wasOk());
    require(file.replaceWithText("bad preset"));
    require(presets::load(*other,file).failed());
    file.deleteFile();dir.deleteFile();
    #undef require
    printf("18 factory presets, new instance recall, overwrite protection and invalid files OK\n");
}
