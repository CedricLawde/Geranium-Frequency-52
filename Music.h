#include <juce_audio_formats/juce_audio_formats.h>
#include <vector>
using namespace juce;
void music(const char* path){
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatReader> reader(wav.createReaderFor(new FileInputStream(File(path)),true));
    if(!reader||reader->numChannels!=2)std::abort();
    const int sr=int(reader->sampleRate),n=std::min(int(reader->lengthInSamples),sr*12);
    printf("%s (%d Hz)\n",File(path).getFileName().toRawUTF8(),sr);
    std::unique_ptr<AudioProcessor> fx(createPluginFilter());
    for(double fraction:{.15,.50,.80}){
        AudioBuffer<float> in(2,n),block(2,257);
        if(!reader->read(&in,0,n,int64((reader->lengthInSamples-n)*fraction),true,true))std::abort();
        double power[2]{},energy[2]{},peak[2]{},width[2]{},mid[2]{},diff=0;
        for(int pass=0;pass<2;pass++){
            fx->prepareToPlay(sr,257);
            MidiBuffer midi;
            double tone[2]{};
            for(int start=0;start<n+2048;start+=257){
                for(int j=0;j<257;j++){
                    int t=start+j;
                    for(int c=0;c<2;c++)block.setSample(c,j,t<n?in.getSample(c,t)+pass*.04*sin(2*MathConstants<double>::pi*3173*t/sr):0);
                }
                fx->processBlock(block,midi);
                for(int j=0;j<257;j++){
                    int t=start+j-2048;
                    if(t<sr/2||t>=n)continue;
                    double wave=sin(2*MathConstants<double>::pi*3173*t/sr);
                    for(int q=0;q<2;q++){
                        double l=q?block.getSample(0,j):in.getSample(0,t)+pass*.04*wave;
                        double r=q?block.getSample(1,j):in.getSample(1,t)+pass*.04*wave;
                        if(!std::isfinite(l+r))std::abort();
                        if(pass){tone[q]+=(l+r)*wave;continue;}
                        power[q]+=l*l+r*r;peak[q]=std::max({peak[q],fabs(l),fabs(r)});
                        width[q]+=(l-r)*(l-r);mid[q]+=(l+r)*(l+r);
                        if(q)for(int c=0;c<2;c++)diff+=std::pow(block.getSample(c,j)-in.getSample(c,t),2);
                    }
                }
            }
            if(pass)printf("%.0f%% RMS %+.3f peak %+.3f S/M %+.3f residual %.2f tone %+.2f dB\n",100*fraction,10*log10(power[1]/power[0]),20*log10(peak[1]/peak[0]),10*log10(width[1]*mid[0]/width[0]/mid[1]),10*log10(diff/power[0]),20*log10(fabs(tone[1]/tone[0])));
        }
    }
}
