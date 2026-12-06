/* Only the two first profile documents can be retried. At these call sites
 * no profile arrays or document-value aliases have been published yet.
 * Later schema/allocation failures keep the upstream fail-closed state. */
#pragma clang section text=".text2913" rodata=".rodata2913"
typedef unsigned long A;
static A clean(A p){return p&0x00fffffffffffffful;}
static void release_document(A doc,A b){
 /* Exact owning-pool destruction used by stock BuffSettings (187b58..b98):
  * GenericDocument's stack allocator owner is at +20, its linked chunks at
  * +0, user-owned chunk boundary +10, and owned base allocator +20. */
 A owner=*(A*)(doc+0x20);
 if(owner){
  A p=clean(owner),chunk=*(A*)p,user=*(A*)(p+0x10);
  while(chunk&&clean(chunk)!=clean(user)){
   A next=*(A*)(clean(chunk)+0x10);
   ((void(*)(A))(b+0x161e70))(chunk);
   *(A*)p=next;chunk=next;
  }
  A allocator=*(A*)(p+0x20);
  if(allocator)((void(*)(A))(b+0x159f50))(allocator);
  ((void(*)(A))(b+0x159f50))(owner);
 }
 for(unsigned i=0;i<0x58/8;i++)((A*)doc)[i]=0;
}
int profile_config_load2918(A doc,const char*path,A b){
 int result=((int(*)(A,const char*))(b+0x185407c))(doc,path);
 if(result)return result;
 A p=clean(doc);
 if(p!=b+0x187da50&&p!=b+0x187dad0)return 0;
 release_document(b+0x187da50,b);
 release_document(b+0x187dad0,b);
 *(int*)(b+0x187d610)=0;
 return 0;
}
