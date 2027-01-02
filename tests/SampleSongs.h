// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "BandProject.h"
// The songs the distribution checks measure: one genre, one seed (seed*7717), with or without a singer. Each is
// generated once and shared by every check that reads it; the whole set is written up front on all cores (generation
// keeps no shared state), so the checks over many songs cost what one pass over them costs.
#include <map>
#include <mutex>
#include <thread>
#include <tuple>
#include <vector>
namespace samples {
using Key=std::tuple<int,unsigned,bool>;
inline std::map<Key,fga::Project>& store(){static std::map<Key,fga::Project> songs;return songs;}
inline fga::Project make(const Key& k){auto p=samples::band(std::get<0>(k));p.settings.vocalsPresent=std::get<2>(k);fga::generate(p,fga::Scope::song,0,0,std::get<1>(k)*7717U);return p;}
// Write every missing song of the list, in parallel.
inline void prepare(const std::vector<Key>& keys){
    std::vector<Key> todo;for(const auto& k:keys)if(!store().count(k)&&std::find(todo.begin(),todo.end(),k)==todo.end())todo.push_back(k);
    if(todo.empty())return;
    std::vector<fga::Project> made(todo.size());std::mutex lock;size_t next=0;
    auto worker=[&]{for(;;){size_t i;{std::lock_guard<std::mutex> g(lock);if(next>=todo.size())return;i=next++;}made[i]=make(todo[i]);}};
    const unsigned threads=std::max(1u,std::min(8u,std::thread::hardware_concurrency()));
    std::vector<std::thread> pool;for(unsigned t=0;t<threads;++t)pool.emplace_back(worker);for(auto& t:pool)t.join();
    for(size_t i=0;i<todo.size();++i)store().emplace(todo[i],std::move(made[i]));
}
inline const fga::Project& song(int genre,unsigned seed,bool vocals=false){
    const Key k{genre,seed,vocals};auto it=store().find(k);if(it==store().end())it=store().emplace(k,make(k)).first;return it->second;}
inline std::vector<Key> grid(std::initializer_list<int> genres,unsigned seeds,bool vocals=false){
    std::vector<Key> keys;for(int g:genres)for(unsigned s=1;s<=seeds;++s)keys.emplace_back(g,s,vocals);return keys;}
}
