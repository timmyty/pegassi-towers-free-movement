// With the mod on, the buttons in a club do what they do in the street: grab somebody instead of dancing, for one. So each
// visit starts with a note on how to turn it off, with the key from the settings.
struct ClubNotice {
    static constexpr ULONGLONG settle=1500,gone=20000,shown=7000;   // inside for good; away long enough for a new visit
    bool visiting=false,done=false;ULONGLONG since=0,last=0;
    static void keyName(int key,char* out,size_t size){
        if((key>='0'&&key<='9')||(key>='A'&&key<='Z'))snprintf(out,size,"%c",key);
        else if(key>=VK_F1&&key<=VK_F24)snprintf(out,size,"F%d",key-VK_F1+1);
        else if(key>=VK_NUMPAD0&&key<=VK_NUMPAD9)snprintf(out,size,"Num %d",key-VK_NUMPAD0);
        else {
            LONG at=LONG(MapVirtualKeyA(UINT(key),MAPVK_VK_TO_VSC))<<16;
            if((key>=VK_PRIOR&&key<=VK_DOWN)||key==VK_INSERT||key==VK_DELETE||key==VK_DIVIDE)at|=1<<24;
            if(!(at&0xff0000)||GetKeyNameTextA(at,out,int(size))<=0)snprintf(out,size,"key 0x%02X",unsigned(key));
        }
    }
    static void text(int key,char* out,size_t size){
        char k[32];keyName(key,k,sizeof k);
        snprintf(out,size,"Just here to dance? Ctrl + %s turns SprintJumpMantle off",k);
    }
    void tick(bool inside,bool on,ULONGLONG now){
        if(!inside){if(visiting&&now-last>gone)visiting=false;return;}
        if(!visiting||now-last>gone){visiting=true;done=false;since=now;}
        last=now;
        if(done||now-since<settle)return;
        done=true;                                                  // once a visit, also when it is off already
        if(!on||g_toggleKey<=0)return;
        char s[sizeof message];text(g_toggleKey,s,sizeof s);notify(s,shown);
    }
} clubNotice;
