/* The manifest retains the original Chinese-first string format. Optional
 * adjacent English is length-checked against this actual loaded asset. */
static const char *picker_trait_words2928(Kb2912 *s,U off,int english){
 const char *zh=mstr(s,off);
 if(!english||!zh)return zh;
 const char *p=zh,*end=(const char*)(s->manifest+s->manifest_size);
 while(p<end&&*p)p++;
 if(end-p<7||p[1]!=30||p[2]!='E'||p[3]!='N'||p[4]!=31)return zh;
 return p+5;
}
/* Fit only after the real label has an arranged wrap width. A temporary
 * unwrapped font run measures each candidate in the same pixel units that
 * CLabel::SetText passes to its wrap backend. Restore the stock wrap flag
 * before submitting the final text. */
__attribute__((noinline,section(".textpresentation2928"))) static void picker_unit_caption2928(A label,A b){
 if(!label)return;
 A object=ptr(label,0x1c0),value=label+0x180;
 float limit=*(float*)(label+0x14c);
 if(!object||!(limit>4.f&&limit<8192.f))return;
 const char *current=*(unsigned char*)value&1?(const char*)ptr(value,16):(const char*)(value+1);
 char source[185],result[384];U n=0;
 if(!current)return;
 for(U k=0;current[k];k++){
  if(n>=180)return;
  char c=current[k];if(c=='\n'){
   int cjk=n>=3&&(unsigned char)source[n-3]==0xef&&(unsigned char)source[n-2]==0xbc&&(unsigned char)source[n-1]==0x8c;
   if(cjk)continue;
   c=' ';
  }
  source[n++]=c;
 }
 if(!n)return;
 source[n]=0;
 unsigned char *wrap=(unsigned char*)(label+0x22d),saved=*wrap;
 *wrap=0;
 text_raw(label,source,b);
 float (*measure)(A,U,U)=(void*)(b+0x3d84d0);
 if(measure(object,0,0)<=limit-.5f){*wrap=saved;text_raw(label,source,b);return;}
 U pos=0,line=0;
 for(U i=0;i<n;){
  U end=i;
  do{
   if((unsigned char)source[end]==0xef&&end+2<n&&(unsigned char)source[end+1]==0xbc&&(unsigned char)source[end+2]==0x8c){end+=3;break;}
   if(source[end++]==',')break;
  }while(end<n&&source[end]!=' ');
  U start=pos;int space=start&&i&&source[i-1]==' ';
  if(space)result[pos++]=' ';
  for(U k=i;k<end;k++)result[pos++]=source[k];
  result[pos]=0;text_raw(label,result+line,b);
  if(start>line&&measure(object,0,0)>limit-.5f){
   if(!space){for(U k=pos+1;k>start;k--)result[k]=result[k-1];pos++;}
   result[start]='\n';line=start+1;
  }
  i=end;while(i<n&&source[i]==' ')i++;
 }
 *wrap=saved;text_raw(label,result,b);
}
