#ifndef LINKED_LIST
#define LINKED_LIST

#include "libs.hpp"
#include "common.hpp"

namespace list{
  template<typename type>
  class list{
  public:
    type* car;
    list<type>* cdr;

    list(type*);
    list();
    ~list();
    
    list* nth(unsigned int);
    list* last();
    list* behead(list*, bool);

    unsigned int length();
    
    bool nil();

    void remove_nth(unsigned int);
    void reverse(list*);
    void clean(list<type>*);

    void append(list<type>*);
  };

  template<typename type>
  list<type>::list(type* head):
    car(head),
    cdr(NULL)
  {
    
  }

  template<typename type>
  list<type>::list():
    car(NULL),
    cdr(car)
  {
    
  }

  template<typename type>
  list<type>::~list()
  {
    if(car){car->~type();}
  }
  
  template<typename type>
  list<type>* list<type>::nth(unsigned int index)
  {
    list<type>* current=this;
    while(index>0){
      if(!current){
	return current;
      }
      
      current=current->cdr;
      index--;
    }

    return current;
  }
  
  template<typename type>
  list<type>* list<type>::last()
  {
    list<type>* current=this;
    if(current->car){
      while(current->cdr){
	current=current->cdr;
      }
    }

    return current;
  }

  template<typename type>
  list<type>* list<type>::behead(list<type>* prev=NULL, bool destructive=common::signals::NO)
  {
    if(destructive==common::signals::YES){
      delete car;
    }

    if(prev){
      prev->cdr=cdr;
    }

    return cdr;
  }

  template<typename type>
  unsigned int list<type>::length()
  {
    unsigned int i=0;

    list<type>* current=this;
    while(current){
      i++;
      current=current->cdr;
    }

    return i;
  }
  
  template<typename type>
  bool list<type>::nil()
  {
    if(!car && !cdr){
      return common::signals::YES;
    }else{
      return common::signals::NO;
    }
  }

  template<typename type>
  void list<type>::reverse(list<type>* last=NULL)
  {
    list<type>* next=cdr;

    if(next){
      cdr=last;
      next->reverse(this);
    }
  }

  template<typename type>
  void list<type>::remove_nth(unsigned int index)
  {
    list<type>* current=this;
    while(index>1){
      if(current){
	current=current->cdr;
      }
      index--;
    }

    if(index==0){
      return;
    }
    
    if(current){
      list<type>* p=current->cdr;
      if(p){
	current->cdr=current->cdr->cdr;
	p->~list<type>();
      }
    }
  }
  
  template<typename type>
  void list<type>::clean(list<type>* prev=NULL)
  {
    if(!car){
      behead(prev);
    }
    
    if(cdr){
      cdr->clean(this);
    }
  }

  template<typename type>
  void list<type>::append(list<type>* next)
  {
    list<type>* current=this;
    while(current->cdr){
      current=current->cdr;
    }
    
    current->cdr=next;
  }
}

#endif
