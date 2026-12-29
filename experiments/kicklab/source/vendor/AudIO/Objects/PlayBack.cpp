
#include "PlayBack.h"

namespace AudIO
{
    AudioPlayback::AudioPlayback()
        : Object( 0, 2, 1 )
    {}

    void AudioPlayback::load( const std::string& File )
    {
        borrowedFile = nullptr;
        maxSamples = 0;
        readIndex  = 0;
        auto source = std::make_shared<AudioFile<float>>();
        stop();
        source->load( File );
        maxSamples = source->getNumSamplesPerChannel();
        m_file = std::move(source);
    }

    void AudioPlayback::setVolumeAndPan( float Volume, float Pan )
    {
        vp.setParameter( VolumeAndPan::kParamGain, Volume );
        vp.setParameter( VolumeAndPan::kParamPan, Pan );
    }

    void AudioPlayback::prepareToPlay( uint32_t samplerate, uint32_t blocksize )
    {
        Object::prepareToPlay( samplerate, blocksize );
        vp.prepareToPlay( samplerate, blocksize );
    }

    // Extended desktop reader: sample-accurate boundaries, pitch by linear
    // interpolation, and symmetric fades in output-frame time.
    void AudioPlayback::process( AudIO::Buffer<float>& buffer )
    {
        buffer.clearOutputs();
        renderSamples(buffer.getOutputs(),buffer.getNumOutputChannels());
    }

    void AudioPlayback::renderSamples(float* const* outputs,uint32_t channels,uint32_t firstSample)
    {
        const auto* source = file();
        if(!m_playing || !source || maxSamples<=0) return;
        const int begin=std::min(maxSamples-1,int(sliceStart*maxSamples));
        const int end=std::clamp(int(std::ceil(sliceEnd*maxSamples)),begin+1,maxSamples);
        const double fade=std::min(fadeFrames,(end-begin)/pitchRatio*.5);
        for(uint32_t sample=firstSample;sample<blockSize();++sample){
            if(mode==FORWARD&&readIndex>=end){if(m_loop.load())readIndex=begin;else{m_playing=false;break;}}
            if(mode==REVERSE&&readIndex<begin){if(m_loop.load())readIndex=end-1;else{m_playing=false;break;}}
            if(mode==FORWARD)readIndex=std::max(readIndex,double(begin));
            else readIndex=std::min(readIndex,double(end-1));
            const int a=int(readIndex),b=std::min(a+1,end-1);const double f=readIndex-a;
            double envelope=1;
            if(fade>0){envelope=std::clamp(std::min((readIndex-begin)/pitchRatio,(end-1-readIndex)/pitchRatio)/fade,0.0,1.0);}
            if(!m_mute.load() && !m_bypass.load()){
                for(uint32_t ch=0;ch<channels;++ch){
                    auto out=outputs[ch];if(!out)continue;
                    const auto& data=source->samples[std::min<int>(ch,source->getNumChannels()-1)];
                    out[sample]=float((data[a]*(1-f)+data[b]*f)*envelope*vp.getGain(ch));
                }
            }
            readIndex+=mode==FORWARD?pitchRatio:-pitchRatio;
        }
    }

    void AudioPlayback::reset()
    {
        m_file.reset();
        borrowedFile = nullptr;
        readIndex = 0;
    }

    void AudioPlayback::play( bool FromBegin )
    {
        if( FromBegin )
            readIndex = mode==FORWARD?std::min(std::max(0,maxSamples-1),int(sliceStart*maxSamples)):
                std::min(std::max(0,maxSamples-1),std::max(0,int(std::ceil(sliceEnd*maxSamples))-1));

        m_playing.store( maxSamples>0 );
    }

    void AudioPlayback::stop()
    {
        m_playing.store( false );
    }
};
