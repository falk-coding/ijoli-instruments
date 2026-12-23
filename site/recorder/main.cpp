// Spelar in ljudexempel från våra egna plugins. demo <manus> <ut.wav>
#include <JuceHeader.h>
#include <iostream>
struct Head : juce::AudioPlayHead {
  double ppq=0,bpm=120,end=0;
  juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying(true); p.setBpm(bpm); p.setPpqPosition(ppq); p.setTimeSignature(TimeSignature{4,4}); if(end>0) p.setLoopPoints(LoopPoints{0,end}); p.setTimeInSamples((juce::int64)(ppq*60/bpm*48000)); p.setTimeInSeconds(ppq*60/bpm); return p; } };
struct N { double at; bool on; int note; float vel; };
struct Auto { double a,b; juce::String name; float x,y; };
struct Track { std::unique_ptr<juce::AudioPluginInstance> p; std::vector<N> n; std::vector<Auto> au; float gain=1; double from=0,to=1e9; int bus=-1; };
int main(int argc,char**argv){
  juce::ScopedJuceInitialiser_GUI init; const double sr=48000; const int bl=256;
  juce::VST3PluginFormat fmt; Head h; double beats=32, tail=2, start=0; std::vector<Track> t; std::vector<Track> fx;
  auto par=[](juce::AudioPluginInstance&p,const juce::String&n)->juce::AudioProcessorParameter*{ for(auto*q:p.getParameters()) if(q->getName(64).equalsIgnoreCase(n)) return q; std::cerr<<"SAKNAS "<<n<<"\n"; return nullptr; };
  auto load=[&](juce::String path){ juce::OwnedArray<juce::PluginDescription> d; fmt.findAllTypesForFile(d,path); juce::String e; auto p=fmt.createInstanceFromDescription(*d[0],sr,bl,e); if(!p){std::cerr<<e<<"\n";exit(2);} 
    if(p->getTotalNumInputChannels()==0) for(int b=1;b<p->getBusCount(false);++b) p->getBus(false,b)->enable(false);
    p->setNonRealtime(true); p->setPlayHead(&h); p->prepareToPlay(sr,bl); return p; };
  Track*c=nullptr;
  for(auto l:juce::StringArray::fromLines(juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]).loadFileAsString())){
    auto w=juce::StringArray::fromTokens(l," ","\""); for(auto&s:w)s=s.unquoted(); w.removeEmptyStrings(); if(w.isEmpty()||w[0].startsWith("#"))continue;
    if(w[0]=="bpm")h.bpm=w[1].getDoubleValue(); else if(w[0]=="beats")beats=w[1].getDoubleValue(); else if(w[0]=="tail")tail=w[1].getDoubleValue(); else if(w[0]=="start")start=w[1].getDoubleValue(); else if(w[0]=="song")h.end=w[1].getDoubleValue();
    else if(w[0]=="track"||w[0]=="master"){ auto&v=w[0]=="track"?t:fx; v.emplace_back(); c=&v.back(); c->p=load(w[1]); if(w.size()>2)c->gain=w[2].getFloatValue(); }
    else if(w[0]=="preset"){ int f=-1; for(int i=0;i<c->p->getNumPrograms();++i) if(c->p->getProgramName(i)==w[1]) f=i; if(f<0){std::cerr<<"PRESET SAKNAS "<<w[1]<<"\n"; for(int i=0;i<c->p->getNumPrograms();++i) std::cerr<<c->p->getProgramName(i)<<" | "; return 3;} c->p->setCurrentProgram(f); juce::MessageManager::getInstance()->runDispatchLoopUntil(120); 
      juce::AudioBuffer<float> b(juce::jmax(2,c->p->getTotalNumOutputChannels()),bl); b.clear(); juce::MidiBuffer m; c->p->processBlock(b,m); juce::MessageManager::getInstance()->runDispatchLoopUntil(50); }
    else if(w[0]=="set"){ if(auto*q=par(*c->p,w[1])) q->setValue(w[2]=="=" ? w[3].getFloatValue() : q->getValueForText(w[2])); }
    else if(w[0]=="auto") c->au.push_back({w[2].getDoubleValue(),w[3].getDoubleValue(),w[1],w[4].getFloatValue(),w[5].getFloatValue()});
    else if(w[0]=="note"||w[0]=="chord"){ double a=w[1].getDoubleValue(),len=w[2].getDoubleValue(); float v=w[3].getFloatValue(); for(int i=4;i<w.size();++i){ c->n.push_back({a,true,w[i].getIntValue(),v}); c->n.push_back({a+len,false,w[i].getIntValue(),0}); } }
    else if(w[0]=="mute"){ c->from=w[1].getDoubleValue(); c->to=w[2].getDoubleValue(); }
    else if(w[0]=="list"){ for(auto*q:c->p->getParameters()) std::cout<<q->getName(64)<<" = "<<q->getCurrentValueAsText()<<"\n"; for(int i=0;i<c->p->getNumPrograms();++i) std::cout<<c->p->getProgramName(i)<<"\n"; }
  }
  for(auto*v:{&t,&fx}) for(auto&x:*v) std::stable_sort(x.n.begin(),x.n.end(),[](const N&a,const N&b){return a.at<b.at||(a.at==b.at&&!a.on&&b.on);});
  if(argc<3) return 0;
  juce::MessageManager::getInstance()->runDispatchLoopUntil(800);
  const double per=h.bpm/60/sr; const int total=(int)(beats/per+tail*sr); juce::AudioBuffer<float> out(2,total); out.clear(); std::vector<size_t> at(t.size(),0);
  for(int i=0;i<total;i+=bl){ h.ppq=start+i*per; const int n=juce::jmin(bl,total-i); juce::AudioBuffer<float> mix(2,bl); mix.clear();
    for(size_t k=0;k<t.size();++k){ auto&x=t[k]; juce::AudioBuffer<float> b(juce::jmax(2,x.p->getTotalNumOutputChannels()),bl); b.clear(); juce::MidiBuffer m; const double rel=i*per;
      while(at[k]<x.n.size()&&x.n[at[k]].at<rel+bl*per){ auto&e=x.n[at[k]++]; const int s=juce::jlimit(0,bl-1,(int)((e.at-rel)/per)); m.addEvent(e.on?juce::MidiMessage::noteOn(1,e.note,e.vel):juce::MidiMessage::noteOff(1,e.note),s); }
      for(auto&a:x.au) if(rel>=a.a-1e-9&&rel<=a.b+bl*per){ const float f=(float)juce::jlimit(0.0,1.0,(rel-a.a)/juce::jmax(1e-6,a.b-a.a)); if(auto*q=par(*x.p,a.name)) q->setValue(a.x+(a.y-a.x)*f); }
      x.p->processBlock(b,m); float g=x.gain; if(rel<x.from||rel>=x.to) g=0; for(int ch=0;ch<2;++ch) mix.addFrom(ch,0,b,ch,0,bl,g); }
    for(auto&x:fx){ juce::MidiBuffer m; const double rel=i*per; for(auto&a:x.au) if(rel>=a.a-1e-9&&rel<=a.b+bl*per){ const float f=(float)juce::jlimit(0.0,1.0,(rel-a.a)/juce::jmax(1e-6,a.b-a.a)); if(auto*q=par(*x.p,a.name)) q->setValue(a.x+(a.y-a.x)*f);} x.p->processBlock(mix,m); mix.applyGain(x.gain);} 
    for(int ch=0;ch<2;++ch) out.copyFrom(ch,i,mix,ch,0,n); }
  const float pk=out.getMagnitude(0,total); std::cout<<"topp "<<juce::Decibels::gainToDecibels(pk)<<" rms "<<juce::Decibels::gainToDecibels(out.getRMSLevel(0,0,total))<<"\n";
  juce::File f=juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]); f.deleteFile(); juce::WavAudioFormat wf; std::unique_ptr<juce::AudioFormatWriter> w(wf.createWriterFor(new juce::FileOutputStream(f),sr,2,24,{},0)); if(pk>0) out.applyGain(0.89f/pk); w->writeFromAudioSampleBuffer(out,0,total); return 0; }
