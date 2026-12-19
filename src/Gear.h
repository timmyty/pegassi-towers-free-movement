#pragma once
#include <cstdint>
#include <cstddef>

namespace gear {
struct Entity { uint64_t a=0,b=0; bool valid()const{return a||b;} };
struct Rule { uint32_t source,key,value; };
struct Filter {
    uint32_t keys[32]={0xde5b19a5u,0xff04a867u};
    size_t nkeys=2;
    Rule entries[512]{};
    size_t count=0;
    bool active=false;
    bool matches(uint32_t key)const{
        for(size_t i=0;i<nkeys;i++)if(keys[i]==key)return true;
        return false;
    }
    void remove(uint32_t source,uint32_t key){
        for(size_t i=0;i<count;i++){
            if(entries[i].source==source && entries[i].key==key){
                entries[i]=entries[--count];
                return;
            }
        }
    }
    // Track live entries even when paused. Never suppress a rule we cannot restore.
    bool add(uint32_t source,uint32_t key,uint32_t value){
        if(source==key || !matches(key))return false;
        if(!value){remove(source,key);return false;}
        for(size_t i=0;i<count;i++){
            if(entries[i].source==source && entries[i].key==key){
                entries[i].value=value;
                return active;
            }
        }
        if(count>=512)return false;
        entries[count++]={source,key,value};
        return active;
    }
    template<class Add,class Remove>
    void set(bool enable,Add put,Remove drop){
        if(active==enable)return;
        active=enable;
        for(size_t i=0;i<count;i++){
            const auto rule=entries[i];
            if(active)drop(rule.source,rule.key);
            else put(rule.source,rule.key,rule.value);
        }
    }
};
}
