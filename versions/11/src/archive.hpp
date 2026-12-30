#pragma once
// Intermediate geometry interchange used by both the offline viewer and GLB.
void dumpModel(string path){
 ofstream file(path,ios::binary);
 auto put=[&](const auto &x){file.write(reinterpret_cast<const char *>(&x),sizeof(x));};
 auto skin=[&](const Skin& s){for(auto j:s.j)put(float(j));put(s.w);};
 uint32_t count=0;
 #ifndef BARE_SCULPT
 count=fur.size();
 #endif
 uint32_t header[8]={0x464f5833,1,uint32_t(pts.size()),uint32_t(tris.size()),count,uint32_t(jointCount),19,25};
 put(header);
 for(const auto& a:pts){put(a.p);put(a.n);put(a.c);put(a.ao);put(float(a.part));skin(a.skin);}
 for(auto t:tris)put(t);
 #ifndef BARE_SCULPT
 for(auto& h:fur){
  put(h.root);put(h.delta);put(h.bow);put(h.n);put(h.c);put(h.width);put(h.ao);skin(h.skin);
 }
 #endif
 if(!file.good())throw runtime_error("Unable to write geometry");
 ofstream index(path+".charts.csv");
 for(auto& ch:charts)index<<ch.start<<","<<ch.u<<","<<ch.v<<","<<ch.name<<"\n";
}
void savePose(ostream &file,const Pose& pose){
 for(int j=0;j<jointCount;j++){
  auto &m=pose[j];
  for(int i=0;i<3;i++){
   float row[4]={m.r.x[i],m.r.y[i],m.r.z[i],m.t[i]};
   file.write((const char *)row,sizeof(row));
  }
 }
}
Pose readPose(istream &file){
 Pose pose;
 for(int j=0;j<jointCount;j++){
  auto &m=pose[j];
  for(int i=0;i<3;i++){
   float row[4];file.read((char *)row,sizeof(row));m.r.x[i]=row[0];m.r.y[i]=row[1];m.r.z[i]=row[2];m.t[i]=row[3];
  }
 }
 if(!file)throw runtime_error("Missing pose");
 return pose;
}
