#pragma once

// Render at the host's scale so the guide stays crisp on Retina displays.
namespace guide {
struct Entry { const char* name; const char* detail; };
constexpr Entry controls[3][6] = {
    {
        {"Depth", "Sets how much to cut resonances."},
        {"Threshold", "Raise it to catch only stronger peaks."},
        {"Attack", "Lower it for a faster response."},
        {"Release", "Raise it for a slower return to unity."},
        {"Mix", "Blends original and processed audio."},
        {"Delta", "Hear only what is removed, before Mix."}
    },{
        {"Harmonics", "Protects notes and their overtones."},
        {"Transient", "Preserves the initial hit of each sound."},
        {"Presence", "Focuses detection near 3.4 kHz."},
        {"Learn", "Play a reference for 5–10 s, then turn off."},
        {"Reference", "Protects learned peaks. Set to 0% to ignore."},
        {"Spectrum", "Teal shows the result. Red shows the cut."}
    },{
        {"Stereo", "Adjust the link between left and right."},
        {"Stereo Link", "0% is independent. 100% shares each cut."},
        {"Dual Mono", "Processes left and right independently."},
        {"Mid/Side", "Separates the sum and difference signals."},
        {"Mid  /  Side", "Adjust cuts in the centre and sides separately."},
        {"Mono", "Sums both channels, even at 0% Mix."}
    }
};
inline void paint(Graphics& g, bool about, const Processor& proc){
    g.setColour(Colour(0xff151f23));g.fillRect(0,56,980,384);
    const Colour text(0xffedf2f4),muted(0xffbdcbd0);
    auto line=[&](String s,int x,int y,int w,float size,Colour colour,bool bold=false){
        g.setColour(colour);
        g.setFont(FontOptions(size,bold?Font::bold:Font::plain));
        g.drawFittedText(s,x,y,w,roundToInt(size+7),Justification::centredLeft,1,.9f);
    };
    if(about){
        line("GERANIUM",54,109,400,16,aqua,true);
        line("Frequency 52",50,141,455,49,text,true);
        line("Dynamic resonance suppressor",54,210,432,20,muted);
        line(String("Version  ")+JucePlugin_VersionString,54,267,416,24,aqua,true);
        g.setColour(Colour(0xff354349));g.drawVerticalLine(493,109,345);
        auto row=[&](int y,String name,String value){
            line(name,546,y,144,14,muted,true);
            line(value,695,y-2,263,18,text,true);
        };
        row(118,"DEVELOPER","Geranium");
        auto type=proc.wrapperType;
        row(173,"FORMAT",type==AudioProcessor::wrapperType_AudioUnit?"Audio Unit":
            type==AudioProcessor::wrapperType_Undefined?"Preview":AudioProcessor::getWrapperTypeDescription(type));
        row(228,"LATENCY",String(proc.getLatencySamples())+" samples");
        row(283,"BUILT WITH","JUCE");
        line("Your settings stay active while this page is open.",54,375,860,15,muted);
        return;
    }
    const char* headings[]={"REDUCTION","DETECTION & LEARNING","CHANNELS"};
    for(int col=0;col<3;col++){
        int x=22+col*325;
        if(col){g.setColour(Colour(0xff354349));g.drawVerticalLine(x-20,78,419);}
        line(headings[col],x,72,296,14,aqua,true);
        for(int i=0;i<6;i++){
            auto entry=controls[col][i];
            int y=106+53*i;
            line(entry.name,x,y,298,16,text,true);
            line(String::fromUTF8(entry.detail),x,y+21,298,14,muted);
        }
    }
}
}
