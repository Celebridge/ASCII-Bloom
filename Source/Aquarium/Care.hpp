#pragma once
#include "Library.hpp"
#include <optional>

// Optional companion to the visual stock list. A wall-clock change, an
// absent provider or missing care data must never affect a saved exhibit.
namespace aquarium::care {
struct Animal {
    int habitat;
    int species;
    int ordinal; // Left intact when stock is appended or removed from the tail.
    bool present(const Plan& p)const{
        return p.habitat==habitat && available(species) && ordinal>=0 && ordinal<p.count[species];
    }
};
struct Appetite { float hunger; };
struct Maintenance { float cleanliness; bool cleaningDue; };
enum class Request { Feed, Clean };
struct Command {Request kind;int habitat;std::optional<Animal> animal;};
class Provider {
public:
    virtual ~Provider()=default;
    virtual std::optional<Appetite> appetite(Animal who)const=0;
    virtual std::optional<Maintenance> maintenance(int habitat)const=0;
    virtual bool handle(const Command& command)=0;
    // Save separately from A1. Old designs do not require any care state.
    virtual std::string snapshot(int habitat)const=0;
    virtual bool restore(int habitat,const std::string& record)=0;
};
struct Port {
    Provider *provider=nullptr; // Non-owning. No provider is registered in v1.
    std::optional<Appetite> appetite(const Plan& p,Animal a)const{
        if(!provider || !a.present(p))return std::nullopt;
        return provider->appetite(a);
    }
    std::optional<Maintenance> maintenance(const Plan& p)const{
        if(!provider || !valid(p))return std::nullopt;
        return provider->maintenance(p.habitat);
    }
    bool perform(const Plan& p,const Command& cmd)const{
        if(!provider||!valid(p)||p.habitat!=cmd.habitat)return false;
        if(cmd.kind==Request::Feed && (!cmd.animal||!cmd.animal->present(p)))return false;
        if(cmd.kind==Request::Clean && cmd.animal)return false;
        return provider->handle(cmd);
    }
};
}
