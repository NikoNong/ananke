/* Translated preview descriptions for the four stock-toggle variants. */
typedef struct {unsigned character;char zh[28], en[46], detail[208], english[210];} WardTrait;
static const WardTrait ward_traits[] = {
 {65001,"罗马城垣","Walls of Rome","守在本国城市时，敌方陆军主动攻击造成的直接伤害降低10%。","While defending a city of your own country, take 10% less direct damage from attacking land units."},
 {65002,"蒙吉萨突阵","Montgisard Charge","率陆上骑兵主动攻击敌方步兵时，直接伤害提高8%。","Cavalry on land deal 8% more direct damage when attacking enemy infantry."},
 {65003,"渡口迂回","Flanking at the Ford","率陆上远程部队从两格或更远主动攻击敌方陆军时，直接伤害提高8%。","Land ranged units deal 8% more direct damage when attacking enemy land troops from at least two tiles away."},
 {65004,"普瓦捷列阵","The Line at Poitiers","所部陆军与本国其他陆军相邻时，敌方骑兵主动攻击造成的直接伤害降低10%。多队相邻只算一次。","While your land unit stands beside another land unit of your country, take 10% less direct damage from attacking cavalry. The reduction applies once."},
 {65005,"北非疾驰","North African Charge","贝利撒留率陆上骑兵，主动攻击城外的敌方陆军时，直接伤害提高8%。","When Belisarius commands cavalry on land and attacks enemy land troops outside a city, direct damage increases by 8%."},
 {65006,"攻城先锋","Vanguard at the Walls","熙德率陆上步兵主动攻击守在本国城市的敌方陆军时，直接伤害提高10%。","When El Cid commands infantry on land, direct attacks against enemy land troops defending a city of their own country deal 10% more damage."},
 {65007,"诱骑伏射","Ambush Volley","拜巴尔斯率陆上远程部队主动攻击敌方陆上骑兵时，直接伤害提高8%。","When Baybars commands ranged troops on land, direct attacks against enemy cavalry on land deal 8% more damage."},
 {65008,"据岭放箭","Highland Archers","高仙芝率陆上远程部队站在山地格时，主动攻击敌方陆军的直接伤害提高10%。","When Gao Xianzhi commands ranged troops on a mountain tile, direct attacks against enemy land troops deal 10% more damage."}
};
static const WardTrait *ward_trait(unsigned id){
 if(id>=65009u&&id<=65025u)return gold_field2928(id,GS_TRAIT2928,0);
 return id>=65001u && id<=65008u?&ward_traits[id-65001u]:0;
}
