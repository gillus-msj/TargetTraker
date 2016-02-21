/*
 * Stack.cpp
 *
 *  Created on: 23 juil. 2014
 *      Author: gilles Monzat de Saint Julien
 */

#include "Stack.h"
#include "arduino.h"

Stack::Stack()
{
	top = -1 ;
	size = INITIAL_SIZE ;
	data = new int[ size ] ;
}

void Stack::resize()
{
	// create a bigger sized array
	int newSize = size + INITIAL_SIZE ;
	int* temp = new int[ size ] ;

	// copy values to new array
	for ( int i = 0 ; i < size ; i++ ) {
		temp[ i ] = data[ i ] ;
	}
	// free old array memory
	delete [] data ;
	// now data points to new array
	data = temp ;
	size = newSize ;
}
void Stack::Push( int element )
{
	if ( top >= size )
	{
		// not big enough, double it !
		resize () ;
	}
	data[ ++top ] = element ;
}

void Stack::clear()
{
	top = -1 ;	
}

int Stack::Pop()
{
	if ( top == -1 )
	{
		Serial.println("INTERNAL ERROR !") ;
	}
	return data[ top-- ] ;
}

int Stack::Top()
{
	return data[ top ] ;
}

int Stack::Size()
{
	return top + 1 ;
}

bool Stack::isEmpty()
{
	return ( top == -1 ) ? true : false ;
}


