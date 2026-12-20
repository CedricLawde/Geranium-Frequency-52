const Colour aqua(0xff47e1e2), coral(0xffff414b), ink(0xff121619);
struct Skin:LookAndFeel_V4{
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float v,float a,float b,Slider& s)override{
        float r=std::min(w,h)*.47f,c=x+w*.5f,d=y+h*.5f,t=a+v*(b-a);
        auto colour=s.findColour(Slider::rotarySliderFillColourId);
        for(int i=0;i<=30;i++){
            float u=a+(b-a)*i/30;
            g.setColour(u<=t?colour:Colour(0xff515961));
            g.drawLine(c+sin(u)*r*.84f,d-cos(u)*r*.84f,c+sin(u)*r,d-cos(u)*r,1.8f);
        }
        r*=.76f;
        g.setColour(Colours::black.withAlpha(.6f));g.fillEllipse(c-r-2,d-r,2*r+4,2*r+5);
        g.setGradientFill(ColourGradient(Colour(0xff535c64),c,d-r,Colour(0xff23272c),c,d+r,false));
        g.fillEllipse(c-r,d-r,2*r,2*r);
        g.setColour(Colours::white);g.drawLine(c+sin(t)*r*.6f,d-cos(t)*r*.6f,c+sin(t)*r*.91f,d-cos(t)*r*.91f,2.4f);
    }
    void drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float,float,Slider::SliderStyle,Slider& s)override{
        float c=x+w*.5f;
        g.setColour(ink);g.fillRoundedRectangle(c-4,y,8,h,4);
        g.setColour(s.findColour(Slider::trackColourId));g.fillRect(c-1,pos,2.f,float(y+h)-pos);
        g.setColour(ink);g.fillRoundedRectangle(c-13,pos-14,26,31,4);
        g.setGradientFill(ColourGradient(Colour(0xff616a71),c,pos-13,Colour(0xff292e34),c,pos+13,false));
        g.fillRoundedRectangle(c-11,pos-13,22,26,3);
        g.setColour(Colours::white);g.drawHorizontalLine(int(pos),c-10,c+10);
    }
};
#include "Guide.h"
#include "Library.h"
struct Panel:AudioProcessorEditor,private Timer{
    Processor& proc;
    Skin skin;
    Slider sliders[Learn],stereoLink;
    ComboBox mode;
    enum class Page {Controls,Help,About,Presets};
    struct Nav : TextButton {
        int direction;
        Nav(int dir):TextButton(dir<0?"Previous preset":"Next preset"),direction(dir){}
        void paintButton(Graphics& g,bool over,bool down)override{
            g.fillAll(down?Colour(0xff435460):over?Colour(0xff334149):Colour(0xff222a30));
            g.setColour(over?Colours::white:aqua);
            float x=getWidth()*.5f,y=getHeight()*.5f;
            Path path;path.startNewSubPath(x-direction*2,y-5);
            path.lineTo(x+direction*3,y);path.lineTo(x-direction*2,y+5);
            g.strokePath(path,PathStrokeType(1.8f,PathStrokeType::curved,PathStrokeType::rounded));
        }
    };
    Nav previous{-1},next{1};
    TooltipWindow hints{this,600};
    TextButton presetsButton{"PRESETS"};
    void displayPreset(){
        if(page!=Page::Controls){presetsButton.setButtonText("PRESETS");return;}
        auto active=proc.currentSelection();
        bool changed=false;
        for(int i=0;i<Count;i++)changed|=std::abs(active.reference[i]-proc.params[i]->getValue())>1.e-5f;
        String title=active.name;
        if(title.length()>24)title=title.substring(0,22)+"...";
        if(changed)title+=" *";
        if(presetsButton.getButtonText()!=title)presetsButton.setButtonText(title);
        presetsButton.setTooltip(active.name);
    }
    Library library;
    Page page=Page::Controls;
    TextButton help{"HELP"},about{"ABOUT"},back{"BACK TO CONTROLS"};
    int displayMode=-1;
    std::unique_ptr<ComboBoxParameterAttachment> modeAttachment;
    std::unique_ptr<SliderParameterAttachment> linkAttachment;
    TextButton learn{"LEARN"},delta{"DELTA"};
    std::unique_ptr<SliderParameterAttachment> links[Learn];
    std::unique_ptr<ButtonParameterAttachment> buttons[2];
    float spectrum[64]{},reduction[64]{};
    Panel(Processor& p):AudioProcessorEditor(p),proc(p),library(p,[this]{showPage(Page::Controls);}){
        setLookAndFeel(&skin);setSize(980,440);
        int cx[]={532,650,505,595,685,505,595,782,854,926,685};
        int cy[]={88,88,225,225,225,330,330,113,113,113,330};
        for(int i=0;i<Learn;i++){
            auto& s=sliders[i];addAndMakeVisible(s);
            bool f=i>=Mid&&i<=Mix;
            int w=f?66:i<2?108:82;
            s.setBounds(cx[i]-w/2,cy[i],w,f?282:i<2?118:87);
            s.setSliderStyle(f?Slider::LinearVertical:Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(Slider::TextBoxBelow,false,w,20);
            s.setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
            s.setColour(Slider::rotarySliderFillColourId,i==0||i==4?coral:aqua);
            s.setColour(Slider::trackColourId,i==Side?coral:aqua);
            links[i]=std::make_unique<SliderParameterAttachment>(*p.params[i],s);
            s.textFromValueFunction=[i](double v){return specs[i].max==1?String(roundToInt(v*100))+"%":String(v,1)+specs[i].unit;};
            s.valueFromTextFunction=[i](String v){return v.getDoubleValue()/(specs[i].max==1?100:1);};
            s.updateText();
        }
        for(int j=0;j<2;j++){
            auto& b=j?delta:learn;addAndMakeVisible(b);b.setBounds(800+87*j,12,80,30);
            b.setClickingTogglesState(true);b.setColour(TextButton::buttonOnColourId,j?coral:aqua);
            b.setColour(TextButton::textColourOnId,ink);
            buttons[j]=std::make_unique<ButtonParameterAttachment>(*p.params[Learn+j],b);
        }
        mode.addItemList({"Stereo","Dual Mono","Mid/Side","Mono"},1);
        mode.setBounds(646,11,139,32);addAndMakeVisible(mode);
        modeAttachment=std::make_unique<ComboBoxParameterAttachment>(*p.params[Mode],mode);
        stereoLink.setBounds(760,113,102,282);
        stereoLink.setSliderStyle(Slider::LinearVertical);
        stereoLink.setTextBoxStyle(Slider::TextBoxBelow,false,78,20);
        stereoLink.setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
        stereoLink.setColour(Slider::trackColourId,aqua);
        addAndMakeVisible(stereoLink);
        linkAttachment=std::make_unique<SliderParameterAttachment>(*p.params[Link],stereoLink);
        previous.setBounds(294,10,31,34);next.setBounds(549,10,31,34);
        addAndMakeVisible(previous);addAndMakeVisible(next);
        previous.onClick=[this]{library.step(-1);displayPreset();};
        next.onClick=[this]{library.step(1);displayPreset();};
        presetsButton.setBounds(326,10,222,34);
        presetsButton.setColour(TextButton::buttonColourId,ink);
        presetsButton.setConnectedEdges(Button::ConnectedOnLeft|Button::ConnectedOnRight);
        presetsButton.setColour(TextButton::textColourOffId,aqua);
        addAndMakeVisible(presetsButton);
        library.setBounds(0,56,980,384);addChildComponent(library);
        presetsButton.onClick=[this]{showPage(Page::Presets);};
        help.setBounds(151,12,58,30);
        about.setBounds(214,12,69,30);
        back.setBounds(780,12,179,30);
        addAndMakeVisible(help);addAndMakeVisible(about);addChildComponent(back);
        help.onClick=[this]{showPage(Page::Help);};
        about.onClick=[this]{showPage(Page::About);};
        back.onClick=[this]{showPage(Page::Controls);};
        displayPreset();updateMode();startTimerHz(30);
    }
    ~Panel()override{stopTimer();setLookAndFeel(nullptr);}
    void showPage(Page targetPage){
        page=targetPage;
        bool controls=page==Page::Controls;
        for(auto& slider:sliders)slider.setVisible(controls);
        stereoLink.setVisible(false);
        learn.setVisible(controls);delta.setVisible(controls);mode.setVisible(controls);
        previous.setVisible(controls);next.setVisible(controls);
        displayPreset();
        library.setVisible(page==Page::Presets);
        if(page==Page::Presets)library.open();
        presetsButton.setEnabled(page!=Page::Presets);
        back.setVisible(!controls);
        help.setEnabled(page!=Page::Help);
        about.setEnabled(page!=Page::About);
        if(controls){displayMode=-1;updateMode();}
        repaint();
    }
    bool keyPressed(const KeyPress& key)override{
        if(page!=Page::Controls && key==KeyPress::escapeKey){
            showPage(Page::Controls);return true;
        }
        return AudioProcessorEditor::keyPressed(key);
    }
    void updateMode(){
        int m=proc.getTotalNumInputChannels()==1?int(Mono):mode.getSelectedItemIndex();
        mode.setEnabled(proc.getTotalNumInputChannels()!=1);
        if(m==displayMode)return;
        displayMode=m;
        stereoLink.setVisible(m==Stereo);
        sliders[Mid].setVisible(m==MS);sliders[Side].setVisible(m==MS);
        sliders[Mix].setCentrePosition(m==MS?926:m==Stereo?909:860,254);
        repaint();
    }
    void timerCallback()override{
        if(page!=Page::Controls)return;
        displayPreset();updateMode();
        for(int i=0;i<64;i++){
            auto peak=[&](int j){return std::max(proc.channels[0].meter[j].load(),proc.channels[1].meter[j].load());};
            spectrum[i]=std::max(spectrum[i]*.88f,std::clamp((peak(i)+84)/84,0.f,1.f));
            reduction[i]=peak(i+64);
        }
        repaint(0,55,449,384);
    }
    void paint(Graphics& g)override{
        g.setGradientFill(ColourGradient(Colour(0xff353b41),0,0,Colour(0xff191d21),0,440,false));g.fillRect(getLocalBounds());
        g.setColour(ink);g.fillRect(0,54,980,2);for(int x:{448,740})g.fillRect(x,55,2,385);
        auto label=[&](String t,int x,int y,int w,float size,Colour colour){
            g.setColour(colour);g.setFont(FontOptions(size,Font::bold));g.drawText(t,x,y,w,24,Justification::centred);
        };
        Colour muted(0xffaebac0);
        label("GERANIUM",5,5,139,18,aqua);label("FREQUENCY 52",5,24,139,13,muted);
        if(page!=Page::Controls){
            if(page==Page::Presets)return;
            guide::paint(g,page==Page::About,proc);
            return;
        }
        label("MODE",586,15,56,12,muted);
        if(displayMode==Stereo)label("STEREO LINK",753,91,116,11,muted);
        if(displayMode==Dual||displayMode==Mono)
            label(displayMode==Mono?"MONO SUM":"INDEPENDENT L / R",745,400,230,11,aqua);
        for(int i=0;i<Learn;i++){
            auto& s=sliders[i];if(!s.isVisible())continue;label(String(specs[i].name).toUpperCase(),s.getX(),s.getY()-22,s.getWidth(),11,muted);
        }
        g.setColour(Colour(0xff151f23));g.fillRect(0,56,448,384);
        for(int f:{50,100,200,500,1000,2000,5000,10000}){
            int x=int(448*std::log(f/30.)/std::log(640.));
            g.setColour(Colour(0xff28363a));g.drawVerticalLine(x,90,399);
            label(f>=1000?String(f/1000)+"k":String(f),x-20,62,40,11,muted);
        }
        for(int y=100;y<=400;y+=50){g.setColour(Colour(0xff28363a));g.drawHorizontalLine(y,0,448);}
        for(int j=0;j<2;j++){
            Path path;path.startNewSubPath(0,400);
            for(int i=0;i<64;i++)path.lineTo(i*447.f/63,400-std::max(0.f,300*spectrum[i]-j*reduction[i]*300/84));
            path.lineTo(447,400);path.closeSubPath();
            g.setColour(coral);if(j)g.setGradientFill(ColourGradient(Colour(0xff10949c),0,110,Colour(0xff09363e),0,400,false));
            g.fillPath(path);g.setColour(j?aqua:coral);g.strokePath(path,PathStrokeType(1.2f));
        }
        label("PROCESSED",10,406,126,11,aqua);label("REDUCTION",138,406,102,11,coral);
        label("2048 SAMPLES",310,406,128,11,muted);
    }
};
AudioProcessorEditor* Processor::createEditor(){return new Panel(*this);}
