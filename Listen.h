#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
using namespace juce;
void audition(const char* path,int index){
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatReader> reader(wav.createReaderFor(new FileInputStream(File(path)),true));
    if(!reader||reader->numChannels!=2)std::abort();
    int sr=int(reader->sampleRate),n=12*sr;
    AudioBuffer<float> in(2,n),out(2,n),block(2,257);
    if(!reader->read(&in,0,n,(reader->lengthInSamples-n)/2,true,true))std::abort();
    std::unique_ptr<AudioProcessor> fx(createPluginFilter());
    fx->prepareToPlay(sr,257);
    MidiBuffer midi;
    for(int t=0;t<n+2048;t+=257){
        block.clear();
        if(t<n)for(int c=0;c<2;c++)block.copyFrom(c,0,in,c,t,std::min(257,n-t));
        fx->processBlock(block,midi);
        int start=std::max(0,2048-t);
        for(int c=0;c<2&&start<257;c++)out.copyFrom(c,t+start-2048,block,c,start,std::min(257-start,n+2048-t-start));
    }
    auto rms=[&](AudioBuffer<float>& b){return std::hypot(b.getRMSLevel(0,0,n),b.getRMSLevel(1,0,n));};
    out.applyGain(rms(in)/rms(out));
    float trim=.88f/std::max(in.getMagnitude(0,n),out.getMagnitude(0,n));
    AudioBuffer<float> ab(2,n*2+sr);
    ab.clear();
    for(int c=0;c<2;c++)for(int j=0;j<2;j++){
        int start=j*(n+sr);
        ab.copyFrom(c,start,j?out:in,c,0,n);
        ab.applyGainRamp(c,start,sr/80,0,1);
        ab.applyGainRamp(c,start+n-sr/80,sr/80,1,0);
    }
    ab.applyGain(trim);
    auto file=File::getCurrentWorkingDirectory().getChildFile("AB-"+String(index)+".wav");
    auto stream=file.createOutputStream();
    if(!stream)std::abort();
    stream->setPosition(0);stream->truncate();
    std::unique_ptr<AudioFormatWriter> writer(wav.createWriterFor(stream.release(),sr,2,24,{},0));
    if(!writer||!writer->writeFromAudioSampleBuffer(ab,0,ab.getNumSamples()))std::abort();
}
