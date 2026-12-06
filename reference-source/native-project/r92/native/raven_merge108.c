/* Merge the game's currently selected table in memory. The original byte spans are
 * retained, including variant fields and UTF-8 text. Only the project's new IDs or
 * the original empty chapter-52 preview can be changed. */
#include "raven_merge108.h"
#include <stdint.h>
typedef struct { const char *p,*end; } Slice;
typedef struct { char *data; size_t used,capacity; const RavenMemory108 *mem; } Output;
static int ws(char c){return c==' '||c=='\n'||c=='\r'||c=='\t';}
static const char *space(const char *p,const char *end){while(p<end&&ws(*p))p++;return p;}
static int equal(Slice a,Slice b){
    size_t n=a.end-a.p;
    if(n!=(size_t)(b.end-b.p))return 0;
    for(size_t i=0;i<n;i++)if(a.p[i]!=b.p[i])return 0;
    return 1;
}
static void copy_bytes(char *dest,const char *p,size_t n){for(size_t i=0;i<n;i++)dest[i]=p[i];}
static int put(Output *o,const char *p,size_t n){
    if(n>64u*1024*1024-o->used)return 0;
    if(o->used+n+1>o->capacity){
        size_t cap=o->capacity?o->capacity:4096;
        while(cap<o->used+n+1)cap=cap*2;
        char *next=o->mem->allocate(cap);
        if(!next)return 0;
        if(o->data){copy_bytes(next,o->data,o->used);o->mem->release(o->data);}
        o->data=next;o->capacity=cap;
    }
    copy_bytes(o->data+o->used,p,n);o->used+=n;o->data[o->used]=0;return 1;
}
static int span(Output *o,Slice s){return put(o,s.p,s.end-s.p);}
static int scan_value(const char **cursor,const char *end,Slice *out,unsigned depth){
    const char *p=space(*cursor,end),*begin=p;
    if(p==end||depth>96)return 0;
    char c=*p++;
    if(c=='"'){
        while(p<end&&*p!='"'){
            if((unsigned char)*p<32)return 0;
            if(*p++=='\\'){
                if(p==end)return 0;
                char escape=*p++;
                if(escape=='u'){
                    for(int i=0;i<4;i++){
                        if(p==end)return 0;
                        char h=*p++;if(!((h>='0'&&h<='9')||(h>='a'&&h<='f')||(h>='A'&&h<='F')))return 0;
                    }
                }else if(escape!='"'&&escape!='/'&&escape!='\\'&&escape!='b'&&escape!='f'&&escape!='n'&&escape!='r'&&escape!='t')return 0;
            }
        }
        if(p==end)return 0;
        p++;
    }else if(c=='{'||c=='['){
        char stop=c=='{'?'}':']';
        p=space(p,end);
        if(p==end)return 0;
        if(*p!=stop)for(;;){
            Slice child;
            if(c=='{'){
                if(*p!='"'||!scan_value(&p,end,&child,depth+1))return 0;
                p=space(p,end);if(p==end||*p++!=':')return 0;
            }
            if(!scan_value(&p,end,&child,depth+1))return 0;
            p=space(p,end);if(p==end)return 0;
            if(*p==stop)break;
            if(*p++!=',')return 0;
            p=space(p,end);if(p==end)return 0;
        }
        p++;
    }else if(c=='t'||c=='f'||c=='n'){
        const char *literal=c=='t'?"true":c=='f'?"false":"null";
        for(unsigned j=1;literal[j];j++)if(p==end||*p++!=literal[j])return 0;
    }else{
        if(c=='-'){if(p==end)return 0;c=*p++;}
        if(c<'0'||c>'9')return 0;
        if(c!='0')while(p<end&&*p>='0'&&*p<='9')p++;
        if(p<end&&*p=='.'){
            p++;if(p==end||*p<'0'||*p>'9')return 0;
            while(p<end&&*p>='0'&&*p<='9')p++;
        }
        if(p<end&&(*p=='E'||*p=='e')){
            p++;if(p<end&&(*p=='+'||*p=='-'))p++;
            if(p==end||*p<'0'||*p>'9')return 0;
            while(p<end&&*p>='0'&&*p<='9')p++;
        }
    }
    *cursor=p;out->p=begin;out->end=p;return 1;
}
static int document(const char *data,size_t bytes,char type,Slice *root){
    if(!data||!bytes||bytes>48ul*1024*1024)return 0;
    const char *p=data,*end=data+bytes;
    if(bytes>=3&&(unsigned char)p[0]==239&&(unsigned char)p[1]==187&&(unsigned char)p[2]==191)p+=3;
    return scan_value(&p,end,root,0)&&*root->p==type&&space(p,end)==end;
}
/* Iterators receive only spans validated by scan_value. */
static int next(Slice *cur,Slice *value){
    const char *p=space(cur->p,cur->end);
    if(p<cur->end&&*p==',')p=space(p+1,cur->end);
    if(p==cur->end)return 0;
    if(!scan_value(&p,cur->end,value,0))return 0;
    cur->p=p;return 1;
}
static Slice children(Slice s){return (Slice){s.p+1,s.end-1};}
static int member(Slice *cur,Slice *key,Slice *value){
    if(!next(cur,key))return 0;
    const char *p=space(cur->p,cur->end);
    if(p==cur->end||*p!=':')return 0;
    cur->p=p+1;return next(cur,value);
}
static int field(Slice obj,Slice query,Slice *out){
    if(!obj.p||*obj.p!='{')return 0;
    Slice cur=children(obj),k,v;
    while(member(&cur,&k,&v))if(equal(query,k)){*out=v;return 1;}
    return 0;
}
static Slice literal108(const char *s,size_t n){return (Slice){s,s+n};}
#define LIT108(s) literal108(s,sizeof(s)-1)
static int number(Slice s,unsigned *out){
    if(!s.p||s.p==s.end)return 0;
    unsigned value=0;
    for(const char *p=s.p;p<s.end;p++){
        unsigned c=(unsigned char)*p-'0';
        if(c>9||value>(2147483647u-c)/10)return 0;
        value=value*10+c;
    }
    *out=value;return 1;
}
static int id_of(Slice row,unsigned *id){
    Slice v;return field(row,LIT108("\"Id\""),&v)&&number(v,id);
}
typedef struct {char digits[96];unsigned count,negative;int exponent;} Decimal108;
static int decimal108(Slice s,Decimal108 *n){
    const char *p=s.p;unsigned after=0;int scale=0;
    n->count=0;n->negative=0;
    if(p==s.end)return 0;
    if(*p=='-'){n->negative=1;p++;}
    if(p==s.end||*p<'0'||*p>'9')return 0;
    for(;p<s.end&&*p!='e'&&*p!='E';p++){
        if(*p=='.'){after=1;continue;}
        if(*p<'0'||*p>'9'||n->count==sizeof(n->digits))return 0;
        if(after)scale--;
        if(n->count||*p!='0')n->digits[n->count++]=*p;
    }
    if(p<s.end){
        int negative=0,power=0;
        p++;if(p<s.end&&(*p=='-'||*p=='+')){negative=*p=='-';p++;}
        for(;p<s.end;p++){if(*p<'0'||*p>'9'||power>10000)return 0;power=10*power+(*p-'0');}
        scale+=negative?-power:power;
    }
    while(n->count&&n->digits[n->count-1]=='0'){n->count--;scale++;}
    if(!n->count){n->negative=0;scale=0;}
    n->exponent=scale;return 1;
}
static int numeric108(Slice a,Slice b){
    Decimal108 x,y;
    if(!decimal108(a,&x)||!decimal108(b,&y)||x.count!=y.count||x.negative!=y.negative||x.exponent!=y.exponent)return 0;
    for(unsigned i=0;i<x.count;i++)if(x.digits[i]!=y.digits[i])return 0;
    return 1;
}
static int identity_value114(Slice a,Slice b);
static int same_value(Slice a,Slice b,unsigned depth){
    if(equal(a,b))return 1;
    if(*a.p=='"'&&*b.p=='"')return identity_value114(a,b);
    if((*a.p>='0'&&*a.p<='9')||*a.p=='-')return numeric108(a,b);
    if(depth>96||*a.p!=*b.p||(*a.p!='['&&*a.p!='{'))return 0;
    Slice ca=children(a),cb=children(b),x,y,k;
    if(*a.p=='['){
        while(next(&ca,&x))if(!next(&cb,&y)||!same_value(x,y,depth+1))return 0;
        return !next(&cb,&y);
    }
    unsigned na=0,nb=0;
    while(member(&ca,&k,&x)){
        if(!field(b,k,&y)||!same_value(x,y,depth+1))return 0;
        na++;
    }
    while(member(&cb,&k,&y))nb++;
    return na==nb;
}
static int matches_fields(Slice existing,Slice changes,Slice except){
    Slice it=children(changes),key,want,old;
    while(member(&it,&key,&want)){
        if(except.p&&equal(key,except))continue;
        if(!field(existing,key,&old)||!same_value(old,want,0))return 0;
    }
    return 1;
}
static int overlay(Output *out,Slice donor,Slice changes){
    if(!donor.p)return span(out,changes);
    Slice it=children(donor),k,v,replacement;int comma=0;
    if(!put(out,"{",1))return 0;
    while(member(&it,&k,&v)){
        if(field(changes,k,&replacement))v=replacement;
        if((comma&&!put(out,",",1))||!span(out,k)||!put(out,":",1)||!span(out,v))return 0;
        comma=1;
    }
    it=children(changes);
    while(member(&it,&k,&v)){
        if(field(donor,k,&replacement))continue;
        if((comma&&!put(out,",",1))||!span(out,k)||!put(out,":",1)||!span(out,v))return 0;
        comma=1;
    }
    return put(out,"}",1);
}
typedef struct { unsigned id,duplicate,seen; Slice row; } IndexEntry;
static IndexEntry *lookup(IndexEntry *index,size_t cap,unsigned id){
    size_t bucket=(id*2654435761u)&(cap-1);
    while((index[bucket].row.p||index[bucket].seen)&&index[bucket].id!=id)bucket=(bucket+1)&(cap-1);
    return index+bucket;
}
int raven_rows108(const char *stock,size_t size,const char *plan,size_t bytes,int mode,
                  const RavenMemory108 *mem,char **result,size_t *length){
    *result=0;*length=0;
    Slice base,patch;
    if(!document(stock,size,'[',&base)||!document(plan,bytes,'[',&patch))return -1;
    Slice cur=children(base),row;
    size_t count=0,patch_count=0,capacity=2;
    while(next(&cur,&row))if(++count>131072)return -1;
    cur=children(patch);
    while(next(&cur,&row))if(++patch_count>131072)return -1;
    while(capacity<2*(count+patch_count+1))capacity*=2;
    IndexEntry *index=mem->allocate(capacity*sizeof(*index));
    if(!index)return -1;
    for(size_t i=0;i<capacity;i++){index[i].row.p=0;index[i].duplicate=0;index[i].seen=0;}
    cur=children(base);
    int status=-1;Output additions={.mem=mem},out={.mem=mem};
    struct { Slice from,to; } edits[4];
    unsigned total_edits=0;
    while(next(&cur,&row)){
        unsigned id;
        if(!id_of(row,&id))goto end;
        IndexEntry *where=lookup(index,capacity,id);
        if(where->row.p){where->duplicate=1;continue;}
        *where=(IndexEntry){id,0,0,row};
    }
    cur=children(patch);unsigned previous=0;
    while(next(&cur,&row)){
        if(*row.p!='[')goto end;
        Slice args=children(row),idval,ref,changes,fallback,extra;
        unsigned id,donor,actual;
        if(!next(&args,&idval)||!next(&args,&ref)||!next(&args,&changes)||!next(&args,&fallback)||next(&args,&extra)||
           !number(idval,&id)||!number(ref,&donor)||!id||(mode!=3&&id<=previous)||!id_of(changes,&actual)||id!=actual)goto end;
        previous=id;
        IndexEntry *existing=lookup(index,capacity,id);
        if(existing->duplicate||existing->seen)goto end;
        /* Skill loading links only adjacent UpgradeId/Id rows. Preserve the
         * reviewed family order in mode 3 while still rejecting duplicate IDs,
         * collisions and bad schemas. Other tables retain sorted-ID input. */
        existing->id=id;existing->seen=1;
        if(existing->row.p){
            if(matches_fields(existing->row,changes,(Slice){0}))continue;
            if(total_edits==4)goto end;
            if(mode==2&&id>=32760&&id<=32763){
                static const char old_names[][13]={"\"Raven92001\"","\"Raven92002\"","\"Raven92003\"","\"Raven92004\""};
                static const char new_names[][15]={"\"ew7dyn_32760\"","\"ew7dyn_32761\"","\"ew7dyn_32762\"","\"ew7dyn_32763\""};
                Slice key=LIT108("\"Photo\""),before,after;
                unsigned i=id-32760;
                if(!field(existing->row,key,&before)||!field(changes,key,&after)||
                   !equal(before,literal108(old_names[i],12))||!equal(after,literal108(new_names[i],14))||
                   !matches_fields(existing->row,changes,key))goto end;
                edits[total_edits].from=before;edits[total_edits++].to=after;continue;
            }
            Slice preview,cover,desc,new_preview;
            if(mode!=1||id!=52||!field(existing->row,LIT108("\"GeneralId\""),&preview)||
               !same_value(preview,LIT108("[]"),0)||!field(existing->row,LIT108("\"CoverId\""),&cover)||
               !equal(cover,LIT108("52"))||!field(existing->row,LIT108("\"DescriptionId\""),&desc)||
               !equal(desc,LIT108("52"))||!field(changes,LIT108("\"GeneralId\""),&new_preview))goto end;
            edits[total_edits].from=preview;edits[total_edits++].to=new_preview;
            continue;
        }
        IndexEntry *origin=donor?lookup(index,capacity,donor):0;
        if(origin&&origin->duplicate)goto end;
        if((additions.used||count)&&!put(&additions,",",1))goto end;
        if(donor&&(!origin||!origin->row.p)){
            if(!id_of(fallback,&actual)||actual!=id||!span(&additions,fallback))goto end;
        }else if(!overlay(&additions,origin?origin->row:(Slice){0},changes))goto end;
    }
    if(!additions.used&&!total_edits){status=0;goto end;}
    const char *keep=stock;
    for(unsigned n=0;n<total_edits;n++){
        int first=-1;
        for(unsigned i=0;i<total_edits;i++)
            if(edits[i].from.p>=keep&&(first<0||edits[i].from.p<edits[first].from.p))first=(int)i;
        if(first<0||!put(&out,keep,edits[first].from.p-keep)||!span(&out,edits[first].to))goto end;
        keep=edits[first].from.end;
    }
    if(!put(&out,keep,base.end-1-keep)||!put(&out,additions.data,additions.used)||
       !put(&out,base.end-1,stock+size-(base.end-1)))goto end;
    *result=out.data;*length=out.used;out.data=0;status=1;
end:
    if(out.data)mem->release(out.data);
    if(additions.data)mem->release(additions.data);
    mem->release(index);
    return status;
}
typedef struct { Slice entire,name,attributes; unsigned closing,empty; } Tag108;
static int starts(const char *p,const char *end,const char *pattern){
    while(*pattern){if(p>=end||*p++!=*pattern++)return 0;}return 1;
}
static const char *after(const char *p,const char *end,const char *term){
    for(;p<end;p++)if(starts(p,end,term)){while(*term++){p++;}return p;}
    return 0;
}
static int xml_name(char c){
    return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==':'||c=='_'||c=='-'||c=='.';
}
static int xml_tag(Slice *cursor,Tag108 *tag){
    const char *p=cursor->p,*end=cursor->end;
    while(p<end){
        if(*p++!='<')continue;
        const char *start=p-1;
        if(starts(p,end,"!--")){p=after(p+3,end,"-->");if(!p)return -1;continue;}
        if(starts(p,end,"![CDATA[")){p=after(p+8,end,"]]>");if(!p)return -1;continue;}
        if(starts(p,end,"?")){p=after(p+1,end,"?>");if(!p)return -1;continue;}
        if(p==end||*p=='!')return -1;
        tag->closing=(*p=='/');p+=tag->closing;
        tag->name.p=p;while(p<end&&xml_name(*p))p++;
        if(tag->name.p==p)return -1;
        tag->name.end=p;tag->attributes.p=p;
        char quote=0;
        while(p<end){
            char c=*p;
            if(quote){if(c==quote)quote=0;}
            else if(c=='\''||c=='"')quote=c;
            else if(c=='>')break;
            else if(c=='<')return -1;
            p++;
        }
        if(p==end)return -1;
        const char *tail=p;
        while(tail>tag->attributes.p&&ws(tail[-1]))tail--;
        tag->empty=tail>tag->attributes.p&&tail[-1]=='/';
        tag->attributes.end=tail-tag->empty;
        tag->entire=(Slice){start,p+1};cursor->p=p+1;return 1;
    }
    cursor->p=end;return 0;
}
static int attribute(Slice *cursor,Slice *name,Slice *v){
    const char *p=space(cursor->p,cursor->end),*end=cursor->end;
    if(p==end)return 0;
    name->p=p;while(p<end&&xml_name(*p))p++;name->end=p;
    if(name->p==p)return -1;
    p=space(p,end);if(p==end||*p++!='=')return -1;
    p=space(p,end);if(p==end||(*p!='"'&&*p!='\''))return -1;
    char quote=*p++;v->p=p;
    while(p<end&&*p!=quote)p++;
    if(p==end)return -1;
    v->end=p;cursor->p=p+1;return 1;
}
static int xml_id(Tag108 tag,unsigned *id){
    Slice cur=tag.attributes,k,v;int n,found=0;
    while((n=attribute(&cur,&k,&v))==1){
        if(equal(k,LIT108("id"))){if(found||!number(v,id))return 0;found=1;}
    }
    return n==0&&found;
}
static int xml_same(Tag108 existing,Tag108 authored){
    Slice c=authored.attributes,key,val;
    int n;
    while((n=attribute(&c,&key,&val))==1){
        Slice orig=existing.attributes,k,v;int seen=0,r;
        while((r=attribute(&orig,&k,&v))==1){
            if(equal(key,k)){if(seen++||!equal(val,v))return 0;}
        }
        if(r<0||seen!=1)return 0;
    }
    return n==0;
}
typedef struct { unsigned id,seen; Tag108 tag; } XmlAddition108;
int raven_xml108(const char *stock,size_t size,const char *plan,size_t bytes,int dialogues,
                 const RavenMemory108 *mem,char **result,size_t *length){
    *result=0;*length=0;
    if(!stock||!plan||!size||size>48ul*1024*1024||!bytes||bytes>1024*1024)return -1;
    Slice child=dialogues?LIT108("dialogue"):LIT108("map"),parent=dialogues?LIT108("dialogues"):LIT108("maps");
    Slice targets={plan,plan+bytes};Tag108 tag;
    unsigned count=0;int n;
    while((n=xml_tag(&targets,&tag))==1){if(++count>4096)return -1;}
    if(n<0||!count)return -1;
    XmlAddition108 *adds=mem->allocate(count*sizeof(*adds));
    if(!adds)return -1;
    int status=-1;
    Output out={.mem=mem};
    targets=(Slice){plan,plan+bytes};
    for(unsigned i=0;i<count;i++){
        if(xml_tag(&targets,&tag)!=1||!equal(tag.name,child)||tag.closing||!tag.empty||!xml_id(tag,&adds[i].id))goto done;
        adds[i].seen=0;adds[i].tag=tag;
        for(unsigned j=0;j<i;j++)if(adds[i].id==adds[j].id)goto done;
    }
    Slice xml={stock,stock+size};
    const char *insert=0;unsigned depth=0,scope=0;
    while((n=xml_tag(&xml,&tag))==1){
        if(tag.closing){
            if(!depth)goto done;
            if(scope==depth){
                if(!equal(tag.name,parent))goto done;
                insert=tag.entire.p;scope=0;
            }
            depth--;continue;
        }
        if(equal(tag.name,parent)){
            if(scope||insert||tag.empty)goto done;
            scope=depth+1;
        }else if(scope&&depth==scope&&equal(tag.name,child)){
            unsigned id;
            if(!xml_id(tag,&id))goto done;
            for(unsigned i=0;i<count;i++)if(adds[i].id==id){
                if(adds[i].seen||!xml_same(tag,adds[i].tag))goto done;
                adds[i].seen=1;break;
            }
        }
        if(!tag.empty&&++depth>256)goto done;
    }
    if(n<0||depth||scope||!insert)goto done;
    unsigned inserted=0;
    for(unsigned i=0;i<count;i++)if(!adds[i].seen){
        if(!inserted&&!put(&out,stock,insert-stock))goto done;
        if(!span(&out,adds[i].tag.entire)||!put(&out,"\n",1))goto done;
        inserted++;
    }
    if(!inserted){status=0;goto done;}
    if(!put(&out,insert,stock+size-insert))goto done;
    *result=out.data;*length=out.used;out.data=0;status=1;
done:
    if(out.data)mem->release(out.data);
    mem->release(adds);
    return status;
}

/* Reviewed permanent changes to existing gameplay rows. Work on a private document
 * until all expected identities, old values, and progression anchors have matched. */
typedef struct {unsigned id, copies, seen, chain; Slice identity, fields; int conflict;} FieldPlan114;
typedef struct {unsigned after,id,present,emitted; Slice row;} Insert114;

static int stock_id114(Slice row,unsigned *id){
    Slice v;
    if(!field(row,LIT108("\"Id\""),&v))return 0;
    if(*v.p!='-')return number(v,id);
    v.p++;
    if(!number(v,id))return 0;
    *id=0u-*id;return 1;
}
static int cell114(Slice desired, int has, Slice actual){
    if(*desired.p!='[')return 0;
    Slice cur=children(desired),present,want,extra;
    unsigned flag;
    if(!next(&cur,&present)||!number(present,&flag)||flag>1||flag!=(unsigned)has)return 0;
    if(!flag)return !next(&cur,&extra);
    return next(&cur,&want)&&!next(&cur,&extra)&&same_value(actual,want,0);
}
static int both114(Slice pair,Slice *before,Slice *after){
    if(*pair.p!='[')return 0;
    Slice cur=children(pair),extra;
    return next(&cur,before)&&next(&cur,after)&&!next(&cur,&extra);
}
static int char114(const char **pos,const char *end,unsigned *result){
    const unsigned char *p=(const unsigned char *)*pos,*limit=(const unsigned char *)end;
    unsigned c=*p++;
    if(c=='\\'){
        if(p==limit)return 0;
        c=*p++;
        if(c=='u'){
            c=0;
            for(unsigned part=0;part<2;part++){
                if(limit-p<4)return 0;
                unsigned v=0;
                for(int i=0;i<4;i++){
                    unsigned h=*p++;
                    if(h>='0'&&h<='9')h-='0';
                    else if((h|32)>='a'&&(h|32)<='f')h=(h|32)-'a'+10;
                    else return 0;
                    v=(v<<4)|h;
                }
                if(part){if(v<0xdc00||v>0xdfff)return 0;c=0x10000+((c-0xd800)<<10)+(v-0xdc00);break;}
                c=v;if(v<0xd800||v>0xdfff)break;
                if(v>0xdbff||limit-p<2||p[0]!='\\'||p[1]!='u')return 0;
                p+=2;
            }
        }else if(c=='n')c='\n';else if(c=='r')c='\r';else if(c=='t')c='\t';
        else if(c=='b')c='\b';else if(c=='f')c='\f';
    }else if(c>=128){
        unsigned n=c<0xe0?1:c<0xf0?2:3;
        if(c<0xc2||c>0xf4||(size_t)(limit-p)<n)return 0;
        c&=0x7f>>(n+1);
        for(unsigned i=0;i<n;i++){if((*p&0xc0)!=0x80)return 0;c=c*64+(*p++&63);}
    }
    *pos=(const char *)p;*result=c;return 1;
}
static int identity_value114(Slice a, Slice b){
    if(equal(a,b))return 1;
    if(*a.p!='"'||*b.p!='"')return same_value(a,b,0);
    const char *p=a.p+1,*q=b.p+1;
    while(p<a.end-1&&q<b.end-1){
        unsigned x,y;
        if(!char114(&p,a.end-1,&x)||!char114(&q,b.end-1,&y)||x!=y)return 0;
    }
    return p==a.end-1&&q==b.end-1;
}
static int identity114(Slice row,Slice selector){
    static const char keys[][9]={"\"Name\"","\"Photo\"","\"BaseId\"","\"SkinId\""};
    static const unsigned lens[]={6,7,8,8};
    Slice cur=children(selector),v,actual;
    if(!next(&cur,&v))return 0;
    if(!next(&cur,&v))return 1;
    for(unsigned i=0;i<4;i++){
        if(i&&!next(&cur,&v))return 0;
        if(!field(row,literal108(keys[i],lens[i]),&actual))actual=LIT108("null");
        if(!identity_value114(v,actual))return 0;
    }
    return !next(&cur,&v);
}
int raven_roster_layer117(const char *stock,size_t size,const char *markers,size_t bytes){
    Slice base,plan,entry,extra;
    if(!document(stock,size,'[',&base)||!document(markers,bytes,'[',&plan))return -1;
    struct {unsigned id,seen[2]; Slice selector[2];} rows[4]={0};
    Slice list=children(plan);
    for(unsigned i=0;i<4;i++){
        if(!next(&list,&entry)||*entry.p!='[')return -1;
        Slice pair=children(entry);
        for(unsigned side=0;side<2;side++){
            Slice selector,number_id,part;
            unsigned id;
            if(!next(&pair,&selector)||*selector.p!='[')return -1;
            Slice key=children(selector);
            if(!next(&key,&number_id)||!number(number_id,&id))return -1;
            for(unsigned field=0;field<4;field++)if(!next(&key,&part))return -1;
            if(next(&key,&extra)||(side&&rows[i].id!=id))return -1;
            rows[i].id=id;
            rows[i].selector[side]=selector;
        }
        if(next(&pair,&extra)||equal(rows[i].selector[0],rows[i].selector[1]))return -1;
        for(unsigned n=0;n<i;n++)if(rows[n].id==rows[i].id)return -1;
    }
    if(next(&list,&extra))return -1;
    list=children(base);
    while(next(&list,&entry)){
        unsigned id;
        if(!stock_id114(entry,&id))return -1;
        for(unsigned i=0;i<4;i++)if(rows[i].id==id)
            for(unsigned side=0;side<2;side++)
                if(identity114(entry,rows[i].selector[side]))rows[i].seen[side]++;
    }
    for(unsigned side=0;side<2;side++){
        unsigned agreed=0;
        for(unsigned i=0;i<4;i++)if(rows[i].seen[side]==1&&!rows[i].seen[1-side])agreed++;
        if(agreed==4)return (int)side;
    }
    return -1;
}
static int keyvalue114(Output *out,int *comma,Slice key,Slice value){
    if((*comma&&!put(out,",",1))||!span(out,key)||!put(out,":",1)||!span(out,value))return 0;
    *comma=1;return 1;
}
static int wanted114(Slice cell,Slice *value,int *present){
    if(*cell.p!='[')return 0;
    Slice cur=children(cell),flag,extra;
    unsigned n;
    if(!next(&cur,&flag)||!number(flag,&n)||n>1)return 0;
    *present=(int)n;
    return (!n||next(&cur,value))&&!next(&cur,&extra);
}
static int field_status114(Slice row, Slice changes){
    Slice fields=children(changes),key,pair,before,after,actual={0};
    int changed=0;
    while(member(&fields,&key,&pair)){
        int present=field(row,key,&actual);
        if(!both114(pair,&before,&after))return -1;
        if(cell114(after,present,actual))continue;
        if(!cell114(before,present,actual))return -1;
        changed=1;
    }
    return changed;
}
static int render_fields114(Output *out,const char *keep,Slice row,Slice changes){
    int status=field_status114(row,changes);
    if(status!=1)return status;
    Slice fields,key,pair,before,after,actual={0};
    int comma=0;
    if(!put(out,keep,row.p-keep)||!put(out,"{",1))return -1;
    fields=children(row);
    while(member(&fields,&key,&actual)){
        if(field(changes,key,&pair)){
            int keep;
            if(!both114(pair,&before,&after)||!wanted114(after,&actual,&keep))return -1;
            if(!keep)continue;
        }
        if(!keyvalue114(out,&comma,key,actual))return -1;
    }
    fields=children(changes);
    while(member(&fields,&key,&pair)){
        if(field(row,key,&actual))continue;
        int keep;
        if(!both114(pair,&before,&after)||!wanted114(after,&actual,&keep))return -1;
        if(keep&&!keyvalue114(out,&comma,key,actual))return -1;
    }
    return put(out,"}",1)?1:-1;
}
/* A reviewed portrait replacement is still the same officer on re-apply.
 * Accept only the explicitly guarded Photo before/after pair, retaining the
 * name, BaseId, SkinId and duplicate-count checks. */
static int identity_plan146(Slice row,Slice selector,Slice fields){
    if(identity114(row,selector))return 1;
    static const char keys[][9]={"\"Name\"","\"Photo\"","\"BaseId\"","\"SkinId\""};
    static const unsigned lens[]={6,7,8,8};
    Slice cur=children(selector),v,actual;
    if(!next(&cur,&v)||!next(&cur,&v))return 0;
    for(unsigned i=0;i<4;i++){
        if(i&&!next(&cur,&v))return 0;
        if(!field(row,literal108(keys[i],lens[i]),&actual))actual=LIT108("null");
        if(identity_value114(v,actual))continue;
        if(i!=1)return 0;
        Slice pair,before,after,prev,nextval,extra;int bp,ap;
        if(!field(fields,LIT108("\"Photo\""),&pair))return 0;
        Slice parts=children(pair);
        if(!next(&parts,&before)||!next(&parts,&after)||next(&parts,&extra)||
           !wanted114(before,&prev,&bp)||!wanted114(after,&nextval,&ap)||!bp||!ap||
           !identity_value114(prev,v)||!identity_value114(nextval,actual))return 0;
    }
    return !next(&cur,&v);
}
static unsigned find_selector117(unsigned id,Slice row,const FieldPlan114 *edits,
                                 const unsigned *index,unsigned cap){
    unsigned matched=0;
    for(unsigned j=index[id*2654435761u&(cap-1)];j;j=edits[j].chain){
        if(edits[j].id==id&&identity_plan146(row,edits[j].identity,edits[j].fields)){
            if(matched)return (unsigned)-1;
            matched=j;
        }
    }
    return matched;
}

static int apply_fields114(const char *stock,size_t size,const char *plan,size_t bytes,
                           const RavenMemory108 *mem,char **result,size_t *length,int known_roster){
    *result=0;*length=0;
    Slice base,patch,updates,additions,extra,row;
    if(!document(stock,size,'[',&base)||!document(plan,bytes,'[',&patch))return -1;
    Slice args=children(patch);
    if(!next(&args,&updates)||!next(&args,&additions)||next(&args,&extra)||*updates.p!='['||*additions.p!='[')return -1;
    unsigned count=0,cap=2,num_insert=0;
    Slice cur=children(updates);
    while(next(&cur,&row))if(++count>32768)return -1;
    while(cap<2*(count+1))cap*=2;
    cur=children(additions);
    while(next(&cur,&row))if(++num_insert>128)return -1;
    if(known_roster&&num_insert)return -1;
    FieldPlan114 *edits=mem->allocate((count+1)*sizeof(*edits));
    unsigned *index=mem->allocate(cap*sizeof(*index));
    Insert114 *inserts=mem->allocate((num_insert+1)*sizeof(*inserts));
    int status=-1; Output out={.mem=mem};
    if(!edits||!index||!inserts)goto end114;
    for(unsigned i=0;i<cap;i++)index[i]=0;
    cur=children(updates);
    for(unsigned i=1;i<=count;i++){
        Slice sel,copies,fields,first;
        unsigned n,id;
        if(!next(&cur,&row)||*row.p!='[')goto end114;
        Slice parts=children(row);
        if(!next(&parts,&sel)||!next(&parts,&copies)||!next(&parts,&fields)||next(&parts,&extra)||
           *sel.p!='['||*fields.p!='{'||!number(copies,&n)||!n||n>32768)goto end114;
        Slice key=children(sel);
        if(!next(&key,&first)||!number(first,&id))goto end114;
        if(known_roster){
            Slice identity_field;
            for(unsigned k=0;k<4;k++)if(!next(&key,&identity_field))goto end114;
            if(next(&key,&identity_field))goto end114;
        }
        unsigned bucket=id*2654435761u&(cap-1);
        edits[i]=(FieldPlan114){id,n,0,index[bucket],sel,fields,0};index[bucket]=i;
    }
    cur=children(additions);
    for(unsigned i=0;i<num_insert;i++){
        Slice anchor,expected;
        unsigned after,id;
        if(!next(&cur,&row)||*row.p!='[')goto end114;
        Slice pair=children(row);
        if(!next(&pair,&anchor)||!number(anchor,&after)||!next(&pair,&expected)||!id_of(expected,&id)||
           next(&pair,&extra)||after==id)goto end114;
        for(unsigned j=0;j<i;j++)if(id==inserts[j].id||after==inserts[j].after)goto end114;
        inserts[i]=(Insert114){after,id,0,0,expected};
    }
    if(num_insert){
        cur=children(base);
        while(next(&cur,&row)){
            unsigned id;if(!stock_id114(row,&id))goto end114;
            for(unsigned i=0;i<num_insert;i++)if(inserts[i].id==id){
                if(inserts[i].present++||!matches_fields(row,inserts[i].row,(Slice){0}))goto end114;
            }
        }
    }
    /* A named GeneralSettings layer can differ for one officer while every other
       full identity still matches. Decide an officer and all of its duplicates
       together before writing. Unnamed layers and progression remain atomic. */
    if(known_roster){
        cur=children(base);
        while(next(&cur,&row)){
            unsigned id;
            if(!stock_id114(row,&id))goto end114;
            unsigned j=find_selector117(id,row,edits,index,cap);
            if(j==(unsigned)-1)goto end114;
            if(j){
                edits[j].seen++;
                if(field_status114(row,edits[j].fields)<0)edits[j].conflict=1;
            }
        }
    }
    const char *keep=stock;
    int changed=0;
    cur=children(base);
    while(next(&cur,&row)){
        unsigned id;if(!stock_id114(row,&id))goto end114;
        unsigned match=find_selector117(id,row,edits,index,cap);
        if(match==(unsigned)-1)goto end114;
        if(match&&!known_roster&&++edits[match].seen>edits[match].copies)goto end114;
        if(match&&(!known_roster||(edits[match].seen==edits[match].copies&&!edits[match].conflict))){
            int applied=render_fields114(&out,keep,row,edits[match].fields);
            if(applied<0)goto end114;
            if(applied){changed=1;keep=row.end;}
        }
        if(num_insert){
            for(unsigned depth=0;depth<num_insert;depth++){
                unsigned i=0;
                while(i<num_insert&&(inserts[i].after!=id||inserts[i].present||inserts[i].emitted))i++;
                if(i==num_insert)break;
                if(!put(&out,keep,row.end-keep)||!put(&out,",",1)||!span(&out,inserts[i].row))goto end114;
                changed=1;keep=row.end;inserts[i].emitted=1;id=inserts[i].id;
            }
        }
    }
    if(!known_roster)for(unsigned i=1;i<=count;i++)if(edits[i].seen!=edits[i].copies)goto end114;
    for(unsigned i=0;i<num_insert;i++)if(!inserts[i].present&&!inserts[i].emitted)goto end114;
    if(!changed){status=0;goto end114;}
    if(!put(&out,keep,stock+size-keep))goto end114;
    *result=out.data;*length=out.used;out.data=0;status=1;
end114:
    if(edits)mem->release(edits);
    if(index)mem->release(index);
    if(inserts)mem->release(inserts);
    if(out.data)mem->release(out.data);
    return status;
}

int raven_fields114(const char *stock,size_t size,const char *plan,size_t bytes,
                    const RavenMemory108 *mem,char **out,size_t *length){
    return apply_fields114(stock,size,plan,bytes,mem,out,length,0);
}
int raven_people117(const char *stock,size_t size,const char *plan,size_t bytes,
                    const RavenMemory108 *mem,char **out,size_t *length){
    return apply_fields114(stock,size,plan,bytes,mem,out,length,1);
}
