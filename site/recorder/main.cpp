// Spelar in ljudexempel från våra egna plugins. demo <manus> <ut.wav>
#include <JuceHeader.h>
#include <iostream>
bool grabOpen(int,int,const char*); bool grabFrame(); void grabClose(); void grabQuiet();
// FILM_PROP=uiShowKeys=1 sätter en egenskap i pluginens sparade läge (pattern=kick:100 0 ...;snare:... = AD-6:s steg), FILM_SCALE=1.5 förstorar panelen.
// FILM=<ut.mkv> FILM_TRACK=<nr, master räknas efter spåren> FILM_FROM/FILM_TO=<sekunder>: filmar den maskinens panel medan den spelar, 30 rutor/s.
static void prop(juce::AudioPluginInstance&p,const juce::String&name,const juce::String&value){ juce::MemoryBlock mb; p.getStateInformation(mb); auto st=juce::AudioProcessor::getXmlFromBinary(mb.getData(),(int)mb.getSize()); auto*ic=st?st->getChildByName("IComponent"):nullptr; if(!ic) return;
  juce::MemoryBlock pb; pb.fromBase64Encoding(ic->getAllSubText()); auto x=juce::AudioProcessor::getXmlFromBinary(pb.getData(),(int)pb.getSize()); if(!x) return; const size_t used=juce::jmin(pb.getSize(),(size_t)juce::ByteOrder::littleEndianInt((const char*)pb.getData()+4)+9);
  if(name=="pattern"){ if(auto*pt=x->getChildByName("Pattern")) for(auto*v:pt->getChildIterator()){ auto w=juce::StringArray::fromTokens(value.fromFirstOccurrenceOf(v->getStringAttribute("id")+":",false,false).upToFirstOccurrenceOf(";",false,false)," ",""); juce::String on; for(int i=0;i<32;++i) on<<(w[i].getIntValue()>0?'1':'0'); v->setAttribute("on",on); if(w.size()==32) v->setAttribute("vel",w.joinIntoString(" ").replace(" 0"," 50")); for(auto*a:{"cond"}) v->removeAttribute(a); } }
  else x->setAttribute(name,value);
  juce::MemoryBlock nb,o; juce::AudioProcessor::copyXmlToBinary(*x,nb); nb.append((const char*)pb.getData()+used,pb.getSize()-used); ic->deleteAllTextElements(); ic->addTextElement(nb.toBase64Encoding()); juce::AudioProcessor::copyXmlToBinary(*st,o); p.setStateInformation(o.getData(),(int)o.getSize()); }
struct Film { int track=-1; double from=0,to=0; juce::String file; std::unique_ptr<juce::AudioProcessorEditor> ed; juce::Component win; int n=0;
  Film(){ auto v=[](const char*k){ return juce::SystemStats::getEnvironmentVariable(k,{}); }; file=v("FILM"); if(file.isNotEmpty()){ track=v("FILM_TRACK").getIntValue(); from=v("FILM_FROM").getDoubleValue(); to=v("FILM_TO").getDoubleValue(); } }
  void at(int k,juce::AudioPluginInstance&p,double sec){ if(k!=track||sec<from||n<0) return; auto*mm=juce::MessageManager::getInstance();
    if(!ed){ grabQuiet(); const auto pr=juce::SystemStats::getEnvironmentVariable("FILM_PROP",{}); if(pr.isNotEmpty()) prop(p,pr.upToFirstOccurrenceOf("=",false,false),pr.fromFirstOccurrenceOf("=",false,false)); ed.reset(p.createEditorIfNeeded()); if(!ed){ std::cerr<<"SAKNAS panel\n"; exit(5);} win.setOpaque(true); win.setSize(ed->getWidth(),ed->getHeight()); win.addAndMakeVisible(*ed); win.addToDesktop(0); win.setTopLeftPosition(0,0); win.setVisible(true); mm->runDispatchLoopUntil(1500); const double sc=juce::SystemStats::getEnvironmentVariable("FILM_SCALE","1").getDoubleValue(); if(sc!=1){ ed->setSize(juce::roundToInt(ed->getWidth()*sc),juce::roundToInt(ed->getHeight()*sc)); win.setSize(ed->getWidth(),ed->getHeight()); } mm->runDispatchLoopUntil(2500);
      std::cout<<"panel "<<ed->getWidth()<<" x "<<ed->getHeight()<<"\n"; if(!grabOpen(ed->getWidth(),ed->getHeight(),file.toRawUTF8())) exit(6); }
    while(from+n/30.0<=sec){ if(from+n/30.0>=to){ n=-1; grabClose(); ed.reset(); return; } mm->runDispatchLoopUntil(33); grabFrame(); ++n; } }
};
struct Head : juce::AudioPlayHead { bool rolling=false;
  double ppq=0,bpm=120,end=0;
  juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setIsPlaying(rolling); p.setBpm(bpm); p.setPpqPosition(ppq); p.setTimeSignature(TimeSignature{4,4}); if(end>0) p.setLoopPoints(LoopPoints{0,end}); p.setTimeInSamples((juce::int64)(ppq*60/bpm*48000)); p.setTimeInSeconds(ppq*60/bpm); return p; } };
struct N { double at; bool on; int note; float vel; };
struct Auto { double a,b; juce::String name; float x,y; };
struct Track { std::unique_ptr<juce::AudioPluginInstance> p; std::vector<N> n; std::vector<Auto> au; float gain=1; double from=0,to=1e9; int bus=-1; double lufs=0; std::vector<std::unique_ptr<Track>> ins; juce::AudioBuffer<float> stem; };
static double loud(const juce::AudioBuffer<float>&b){ // BS.1770 med grind, 48 kHz
  const double B[2][5]={{1.53512485958697,-2.69169618940638,1.19839281085285,-1.69065929318241,0.73248077421585},{1.0,-2.0,1.0,-1.99004745483398,0.99007225036621}}; const int n=b.getNumSamples(),w=19200,hop=4800; std::vector<double> e((size_t)n,0.0);
  for(int ch=0;ch<2;++ch){ double z[2][2]={}; for(int i=0;i<n;++i){ double x=b.getSample(ch,i); for(int k=0;k<2;++k){ const double y=B[k][0]*x+z[k][0]; z[k][0]=B[k][1]*x-B[k][3]*y+z[k][1]; z[k][1]=B[k][2]*x-B[k][4]*y; x=y; } e[(size_t)i]+=x*x; } }
  std::vector<double> p; for(int i=0;i+w<=n;i+=hop){ double q=0; for(int k=0;k<w;++k)q+=e[(size_t)(i+k)]; p.push_back(q/w); } auto avg=[&](double g){ double q=0;int c=0; for(double x:p) if(x>g){q+=x;++c;} return c?q/c:0.0; }; const double a=avg(std::pow(10.0,(-70+0.691)/10)); const double m=avg(a*0.1); return m>0?-0.691+10*std::log10(m):-99; }
int main(int argc,char**argv){
  juce::ScopedJuceInitialiser_GUI init; const double sr=48000; const int bl=256;
  juce::VST3PluginFormat fmt; Head h; double beats=32, tail=2, start=0; std::vector<Track> t; std::vector<Track> fx;
  auto par=[](juce::AudioPluginInstance&p,const juce::String&n)->juce::AudioProcessorParameter*{ for(auto*q:p.getParameters()) if(q->getName(64).equalsIgnoreCase(n)) return q; std::cerr<<"SAKNAS "<<n<<"\n"; return nullptr; };
  auto load=[&](juce::String path){ juce::OwnedArray<juce::PluginDescription> d; fmt.findAllTypesForFile(d,path); juce::String e; auto p=fmt.createInstanceFromDescription(*d[0],sr,bl,e); if(!p){std::cerr<<e<<"\n";exit(2);} 
    if(p->getTotalNumInputChannels()==0) for(int b=1;b<p->getBusCount(false);++b) p->getBus(false,b)->enable(false);
    p->setNonRealtime(true); p->setPlayHead(&h); p->prepareToPlay(sr,bl); return p; };
  Track*c=nullptr; Track*parent=nullptr;
  for(auto l:juce::StringArray::fromLines(juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]).loadFileAsString())){
    auto w=juce::StringArray::fromTokens(l," ","\""); for(auto&s:w)s=s.unquoted(); w.removeEmptyStrings(); if(w.isEmpty()||w[0].startsWith("#"))continue;
    if(w[0]=="bpm")h.bpm=w[1].getDoubleValue(); else if(w[0]=="beats")beats=w[1].getDoubleValue(); else if(w[0]=="tail")tail=w[1].getDoubleValue(); else if(w[0]=="start")start=w[1].getDoubleValue(); else if(w[0]=="song")h.end=w[1].getDoubleValue();
    else if(w[0]=="track"||w[0]=="master"){ auto&v=w[0]=="track"?t:fx; v.emplace_back(); c=&v.back(); parent=nullptr; c->p=load(w[1]); if(w.size()>2)c->gain=w[2].getFloatValue(); }
    else if(w[0]=="insert"){ jassert(c); auto*o=parent?parent:c; o->ins.push_back(std::make_unique<Track>()); parent=o; c=o->ins.back().get(); c->p=load(w[1]); }
    else if(w[0]=="line"){ juce::MemoryBlock mb; c->p->getStateInformation(mb); auto st=juce::AudioProcessor::getXmlFromBinary(mb.getData(),(int)mb.getSize()); auto*ic=st?st->getChildByName("IComponent"):nullptr; if(!ic){std::cerr<<"SAKNAS state\n";return 4;}
      juce::MemoryBlock pb; pb.fromBase64Encoding(ic->getAllSubText()); auto x=juce::AudioProcessor::getXmlFromBinary(pb.getData(),(int)pb.getSize()); if(!x){std::cerr<<"SAKNAS plugin-xml\n";return 4;}
      const auto len=juce::ByteOrder::littleEndianInt((const char*)pb.getData()+4); const size_t used=juce::jmin(pb.getSize(),(size_t)len+9);
      std::vector<juce::XmlElement*> ls; std::function<void(juce::XmlElement*)> f=[&](juce::XmlElement*e){ if(e->hasTagName("Line")) ls.push_back(e); for(auto*q:e->getChildIterator()) f(q); }; f(x.get()); const int i=w[1].getIntValue(); if(i>=(int)ls.size()){std::cerr<<"SAKNAS Line\n";return 4;}
      ls[(size_t)i]->setAttribute("text",w[2]); ls[(size_t)i]->setAttribute("cast",w[3].getIntValue()); juce::MemoryBlock nb; juce::AudioProcessor::copyXmlToBinary(*x,nb); nb.append((const char*)pb.getData()+used,pb.getSize()-used);
      ic->deleteAllTextElements(); ic->addTextElement(nb.toBase64Encoding()); juce::MemoryBlock o; juce::AudioProcessor::copyXmlToBinary(*st,o); c->p->setStateInformation(o.getData(),(int)o.getSize()); juce::MessageManager::getInstance()->runDispatchLoopUntil(40);
      juce::MemoryBlock z; c->p->getStateInformation(z); auto s2=juce::AudioProcessor::getXmlFromBinary(z.getData(),(int)z.getSize()); juce::MemoryBlock p2; p2.fromBase64Encoding(s2->getChildByName("IComponent")->getAllSubText()); auto x2=juce::AudioProcessor::getXmlFromBinary(p2.getData(),(int)p2.getSize()); std::cout<<"REPLIK "<<(x2&&x2->toString().contains(w[2])?"ok":"FEL")<<" "<<w[2]<<"\n"; }
    else if(w[0]=="lufs") c->lufs=w[1].getDoubleValue();
    else if(w[0]=="preset"){ int f=-1; for(int i=0;i<c->p->getNumPrograms();++i) if(c->p->getProgramName(i)==w[1]) f=i; if(f<0){std::cerr<<"PRESET SAKNAS "<<w[1]<<"\n"; for(int i=0;i<c->p->getNumPrograms();++i) std::cerr<<c->p->getProgramName(i)<<" | "; return 3;} c->p->setCurrentProgram(f); juce::MessageManager::getInstance()->runDispatchLoopUntil(120); 
      juce::AudioBuffer<float> b(juce::jmax(2,c->p->getTotalNumOutputChannels()),bl); b.clear(); juce::MidiBuffer m; c->p->processBlock(b,m); juce::MessageManager::getInstance()->runDispatchLoopUntil(50); }
    else if(w[0]=="set"){ if(auto*q=par(*c->p,w[1])) { q->setValue(w[2]=="=" ? w[3].getFloatValue() : q->getValueForText(w[2])); if(w[2].endsWithChar('%') && std::abs(q->getCurrentValueAsText().getFloatValue()-w[2].getFloatValue())>1.5f) q->setValue(w[2].getFloatValue()/100.0f); std::cout<<"SATT "<<c->p->getName()<<" | "<<w[1]<<" | "<<(w[2]=="="?"= "+w[3]:w[2])<<" | "<<q->getCurrentValueAsText()<<" | "<<q->getValue()<<"\n"; } }
    else if(w[0]=="auto") c->au.push_back({w[2].getDoubleValue(),w[3].getDoubleValue(),w[1],w[4].getFloatValue(),w[5].getFloatValue()});
    else if(w[0]=="note"||w[0]=="chord"){ double a=w[1].getDoubleValue(),len=w[2].getDoubleValue(); float v=w[3].getFloatValue(); for(int i=4;i<w.size();++i){ c->n.push_back({a,true,w[i].getIntValue(),v}); c->n.push_back({a+len,false,w[i].getIntValue(),0}); } }
    else if(w[0]=="mute"){ c->from=w[1].getDoubleValue(); c->to=w[2].getDoubleValue(); }
    else if(w[0]=="list"){ for(auto*q:c->p->getParameters()) std::cout<<q->getName(64)<<" = "<<q->getCurrentValueAsText()<<"\n"; for(int i=0;i<c->p->getNumPrograms();++i) std::cout<<c->p->getProgramName(i)<<"\n"; }
  }
  if(argc<3) return 0;
  for(auto*v:{&t,&fx}) for(auto&x:*v) std::stable_sort(x.n.begin(),x.n.end(),[](const N&a,const N&b){return a.at<b.at||(a.at==b.at&&!a.on&&b.on);});
  if(argc<3) return 0;
  h.rolling=true; Film film;
  juce::MessageManager::getInstance()->runDispatchLoopUntil(800);
  const double per=h.bpm/60/sr; const int total=(int)(beats/per+tail*sr); juce::AudioBuffer<float> out(2,total); out.clear(); std::vector<size_t> at(t.size(),0);
  auto autos=[&](Track&x,double rel){ for(auto&a:x.au) if(rel>=a.a-1e-9&&rel<=a.b+bl*per){ const float f=(float)juce::jlimit(0.0,1.0,(rel-a.a)/juce::jmax(1e-6,a.b-a.a)); if(auto*q=par(*x.p,a.name)) q->setValue(a.x+(a.y-a.x)*f); } };
  for(size_t k=0;k<t.size();++k){ auto&x=t[k]; x.stem.setSize(2,total+bl); x.stem.clear();
    if(film.track>=0&&film.track<(int)t.size()&&(int)k!=film.track) continue;   // vid filmning spelar bara den maskin som syns
    for(int i=0;i<total;i+=bl){ h.ppq=start+i*per; const double rel=i*per; juce::AudioBuffer<float> b(juce::jmax(2,x.p->getTotalNumOutputChannels()),bl); b.clear(); juce::MidiBuffer m;
      while(at[k]<x.n.size()&&x.n[at[k]].at<rel+bl*per){ auto&e=x.n[at[k]++]; const int sm=juce::jlimit(0,bl-1,(int)((e.at-rel)/per)); m.addEvent(e.on?juce::MidiMessage::noteOn(1,e.note,e.vel):juce::MidiMessage::noteOff(1,e.note),sm); }
      autos(x,rel); x.p->processBlock(b,m); film.at((int)k,*x.p,i/sr); if(film.track==(int)k&&(i/bl)%64==0) juce::MessageManager::getInstance()->runDispatchLoopUntil(2); if(film.track==(int)k&&film.n<0) return 0; juce::AudioBuffer<float> d(2,bl); for(int ch=0;ch<2;++ch) d.copyFrom(ch,0,b,ch,0,bl);
      for(auto&f:x.ins){ juce::MidiBuffer mm; autos(*f,rel); f->p->processBlock(d,mm); }
      if(rel>=x.from&&rel<x.to) for(int ch=0;ch<2;++ch) x.stem.copyFrom(ch,i,d,ch,0,bl); }
    if(argc>3){ juce::File sf=juce::File::getCurrentWorkingDirectory().getChildFile(juce::String(argv[3])+"-"+juce::String((int)k)+".wav"); sf.deleteFile(); juce::WavAudioFormat wv; std::unique_ptr<juce::AudioFormatWriter> ww(wv.createWriterFor(new juce::FileOutputStream(sf),sr,2,24,{},0)); juce::AudioBuffer<float> sc; sc.makeCopyOf(x.stem); const float q=sc.getMagnitude(0,total); if(q>0) sc.applyGain(0.7f/q); ww->writeFromAudioSampleBuffer(sc,0,total); }
    const double l=loud(x.stem); if(x.lufs<0) x.gain=(float)juce::Decibels::decibelsToGain(x.lufs-l); std::cout<<x.p->getName()<<" "<<x.p->getProgramName(x.p->getCurrentProgram())<<" loud "<<l<<" gain "<<juce::Decibels::gainToDecibels(x.gain)<<" peak "<<juce::Decibels::gainToDecibels(x.stem.getMagnitude(0,total)*x.gain)<<"\n"; }
  for(int i=0;i<total;i+=bl){ h.ppq=start+i*per; const int n=juce::jmin(bl,total-i); juce::AudioBuffer<float> mix(2,bl); mix.clear(); for(auto&x:t) for(int ch=0;ch<2;++ch) mix.addFrom(ch,0,x.stem,ch,i,bl,x.gain);
    for(auto&x:fx){ juce::MidiBuffer m; autos(x,i*per); x.p->processBlock(mix,m); film.at((int)t.size()+(int)(&x-fx.data()),*x.p,i/sr); mix.applyGain(x.gain);} for(int ch=0;ch<2;++ch) out.copyFrom(ch,i,mix,ch,0,n); }
  const float pk=out.getMagnitude(0,total); std::cout<<"topp "<<juce::Decibels::gainToDecibels(pk)<<" rms "<<juce::Decibels::gainToDecibels(out.getRMSLevel(0,0,total))<<"\n";
  juce::File f=juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]); f.deleteFile(); juce::WavAudioFormat wf; std::unique_ptr<juce::AudioFormatWriter> w(wf.createWriterFor(new juce::FileOutputStream(f),sr,2,24,{},0)); if(pk>0) out.applyGain(0.89f/pk); w->writeFromAudioSampleBuffer(out,0,total); return 0; }
