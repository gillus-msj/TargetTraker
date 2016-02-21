/*
 * Stack.h
 *
 *  Created on: 23 juil. 2014
 *      Author: gilles Monzat de Saint Julien
 */

#ifndef STACK_H_
#define STACK_H_

#include "arduino.h"

#define INITIAL_SIZE	10

class Stack {

private:
	int size ;
	int top ;
	int * data ;
public:
	Stack() ;

	void resize() ;
	void clear() ;
	void Push( int element) ;
	int Pop() ;
	int Top() ;
	int Size() ;

	bool isEmpty() ;
};
#endif /* STACK_H_ */

