#pragma once
#include "Presets.h"

struct Library : Component {
    Processor& processor;
    std::function<void()> close;
    TextButton sounds[6][3],reset{"Default"},save{"Save As"};
    Label status;
    ComboBox users;
    TextEditor name;
    Array<File> files;
    String pending;

    Library(Processor& p,std::function<void()> done):processor(p),close(std::move(done)){
        for(int i=0;i<6;i++)for(int j=0;j<3;j++){
            auto& button=sounds[i][j];
            auto* sound=&presets::factory[i][j];
            button.setButtonText(sound->name);
            button.setBounds(182+259*j,45+36*i,251,30);
            button.onClick=[this,sound]{choose(sound);close();};
            addAndMakeVisible(button);
        }
        reset.setBounds(827,6,124,30);
        reset.onClick=[this]{choose(nullptr);close();};
        users.setBounds(25,304,339,33);
        users.setTextWhenNothingSelected("Load user preset...");
        users.onChange=[this]{
            int i=users.getSelectedItemIndex();
            if(i<0||i>=files.size())return;
            auto result=chooseFile(files[i]);
            if(result.wasOk())close();
            else {message(result.getErrorMessage(),true);users.setSelectedId(0,dontSendNotification);}
        };
        name.setBounds(388,304,412,33);
        name.setInputRestrictions(60);
        name.setTextToShowWhenEmpty("Name your current settings",Colour(0xff9fabb3));
        name.onTextChange=[this]{cancelReplace();message("",false);};
        name.onReturnKey=[this]{if(pending.isEmpty())saveCurrent();};
        save.setBounds(810,304,141,33);
        save.onClick=[this]{saveCurrent();};
        status.setBounds(20,343,934,31);
        addAndMakeVisible(users);addAndMakeVisible(name);addAndMakeVisible(save);
        addAndMakeVisible(status);addAndMakeVisible(reset);
    }
    void choose(const presets::Sound* sound){
        presets::apply(processor,sound);
        processor.selectPreset(sound?sound->name:"Default",false);
    }
    Result chooseFile(File file){
        auto result=presets::load(processor,file);
        if(result.wasOk())processor.selectPreset(file.getFileNameWithoutExtension(),true);
        return result;
    }
    void step(int direction){
        refresh();
        auto active=processor.currentSelection();
        Array<const presets::Sound*> bank;
        bank.add(nullptr);
        int index=0;
        for(auto& group:presets::factory)for(auto& sound:group){
            if(!active.user && active.name==sound.name)index=bank.size();
            bank.add(&sound);
        }
        auto presetKey=[](String value){
           #if JUCE_MAC || JUCE_IOS
            return value.convertToPrecomposedUnicode();
           #else
            return value;
           #endif
        };
        if(active.user)for(int i=0;i<files.size();++i)
            if(presetKey(files[i].getFileNameWithoutExtension())==presetKey(active.name))
                index=bank.size()+i;
        int total=bank.size()+files.size();
        for(int attempt=0;attempt<total;++attempt){
            index=(index+direction+total)%total;
            if(index<bank.size()){choose(bank[index]);return;}
            if(chooseFile(files[index-bank.size()]).wasOk())return;
        }
    }
    void cancelReplace(){pending.clear();save.setButtonText("Save As");}
    void message(String text,bool error){
        status.setColour(Label::textColourId,error?Colour(0xffff9898):aqua);
        status.setText(text,dontSendNotification);
    }
    void refresh(){
        files=presets::folder().findChildFiles(File::findFiles,false,"*.gf52");
        files.sort();
        users.clear(dontSendNotification);
        for(int i=0;i<files.size();i++)users.addItem(files[i].getFileNameWithoutExtension(),i+1);
        users.setEnabled(!files.isEmpty());
        users.setTextWhenNothingSelected(files.isEmpty()?"No user presets yet":"Load user preset...");
    }
    void open(){
        cancelReplace();name.clear();refresh();
        message("Save As stores the current settings and learned profile. Learn and Delta states are included.",false);
    }
    void saveCurrent(){
        String key=name.getText().trim();
        bool confirm=pending.isNotEmpty()&&pending==key;
        auto result=presets::save(processor,presets::folder(),key,confirm);
        cancelReplace();
        if(result.failed()){
            if(result.getErrorMessage().startsWith("Name already used")){
                pending=key;save.setButtonText("Replace");
            }
            message(result.getErrorMessage(),true);return;
        }
        processor.selectPreset(key,true);
        refresh();message("Saved to User Presets: "+key,false);
    }
    void paint(Graphics& g)override{
        g.fillAll(Colour(0xff151f23));
        g.setFont(FontOptions(14,Font::bold));g.setColour(aqua);
        g.drawText("FACTORY PRESETS",25,6,300,30,Justification::centredLeft);
        g.drawText("USER PRESETS",25,268,300,30,Justification::centredLeft);
        g.drawText("SAVE CURRENT SETTINGS",388,268,350,30,Justification::centredLeft);
        g.setColour(Colours::white);
        for(int i=0;i<6;i++)
            g.drawText(presets::groups[i],25,45+i*36,149,30,Justification::centredLeft);
    }
};
