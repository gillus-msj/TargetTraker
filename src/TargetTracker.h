/*
 *      TargetTracker Library v0.4
 *
 *
 *
 *      created on July 2014
 *      by Gilles Monzat de Saint Julien
 *
 *      This program is free software; you can redistribute it and/or modify
 *      it under the terms of the GNU General Public License as published by
 *      the Free Software Foundation; either version 2 of the License, or
 *      (at your option) any later version.
 *
 *      This program is distributed in the hope that it will be useful,
 *      but WITHOUT ANY WARRANTY; without even the implied warranty of
 *      MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *      GNU General Public License for more details.
 *
 *      You should have received a copy of the GNU General Public License
 *      along with this program; if not, write to the Free Software
 *      Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 *      MA 02110-1301, USA.
 */

/* 
 * 						TARGET TRACKER PROTOCOL
 *		GENERAL DEFINITIONS
 *			SOM ( START OF MESSAGE ) 	:  ASCII CHAR '#'
 *			EOM ( END OF MESSAGE ) 	 	:  ASCII CHAR '@'
 *			VALUE_SEPARATOR				:  ASCII CHAR ','
 *			ATTRIBUTES_SEPARATOR		:  ASCII CHAR '.'
 *			TARGET_NAME_SEPARATOR		:  ASCII CHAR '$'
 *			MULTI_ATTRIBUTE_SEPARATOR	:  ASCII CHAR ':'
 *			ATT_TYPE_SEPARATOR			:  ASCII CHAR '%'
 *			TARGET_NAME_SEPARATOR		:  ASCII CHAR '$'
 *			
 * 		HOST TO TARGET MESSAGES:
 * 		
 * 			1) DISCOVERY REQUEST MESSAGE
 * 			
 * 				<SOM><DISCOVERY><EOM> 
 * 				
 * 			2) UPDATE MESSAGE		
 * 			
 * 				<SOM><UPDATE><target id><attribute id><VALUE_SEPARATOR><attribute value> 
 *				   [ATTRIBUTES_SEPARATOR<attribute id><VALUE_SEPARATOR><attribute value>]*
 *				<EOM> 
 *				
 * 				target id	 			::= 1 char, correspond to the target id (without the name) given in the discovery message. 
 * 				attribute id 			::= multi char, correspond to the position of the attribute in the discovery message, starting at id = 0.
 * 				attribute value			::= value in ascii (every char in [0-9], space allowed).
 * 				
 * 			3) CHANGE_RATE MESSAGE
 * 			
 * 				<SOM><CHANGE_RATE><rate><EOM> 
 * 				
 * 				rate 				::= "9600", "19200"..
 * 				
 * 			4) RESET MESSAGE
 * 			
 * 				<SOM><RESET><EOM>  
 * 				 				 				
 * 		TARGET TO HOST
 * 		
 * 			1) DISCOVERY MESSAGE
 * 			
 * 				<SOM><DISCOVERY><target id><target name><TARGET_NAME_SEPARATOR>[< TIMETAG_SEPARATOR > <time tag>]<attributes><EOM>
 * 				
 * 				target id				::= 1 char in range {0-9}.  THIS VERSION (MONO TARGET) : fixed to zero
 * 				target name				::= ascii chars, immediatly following the target id
 * 				attributes				::= < attribute > | < multiAttribute > [ ATTRIBUTES_SEPARATOR < attributes > ]
 * 				multiAttribute      	::= < multiAttribute name > MULTI_ATTRIBUTE_SEPARATOR < attribute > [ MULTI_ATTRIBUTE_SEPARATOR < attribute > ] 
 * 				attribute      	    	::= < Attribute name > [ < attributeType > ] VALUE_SEPARATOR < value >
 * 				attributeType         	::= %[B|I|S|C|R|W]* 
 * 				
 * 			2) UPDATE MESSAGE		
 * 			
 * 				<SOM><UPDATE><target id><attribute id><VALUE_SEPARATOR><attribute value><EOM> 
 * 				target id	 			::= 1 char, correspond to the target id (without the name) given in the discovery message. 
 * 				attribute id 			::= multi char, correspond to the position of the attribute in the discovery message, starting at id = 0.
 * 				attribute value			::= value in ascii (every char in [0-9], space allowed).
 * 				
 * 				
 *  */
#ifndef TARGETTRACKER_H_
#define TARGETTRACKER_H_

#include "internal/TargetTrackerInternal.h"
#include "Arduino.h"
#include <limits.h>

class TargetAttribute ;
//---------------------------------------------------------------------------
//                              TargetTracker
//---------------------------------------------------------------------------
class TargetTracker : protected TargetTrackerInternal
{
public:

	TargetTracker ( const char * targetName, uint8_t maxNbAttributeInUpdateMsg = 20, bool timeTagging = true )
		: TargetTrackerInternal ( targetName, maxNbAttributeInUpdateMsg, timeTagging ){}

	// Main TargetTracker loop: to be called regularly to perform TargetTracker activities
	bool process( void ) 
		{ return TargetTrackerInternal::process () ; }
	
	// Declare an attribute to the target (add all attributes preferentially before
	// first call to process() to avoid sending multiple declaration messages to the host)
	void add( TargetAttribute & attribute, void (*callback) ( void ) = NULL ) 
		{ return TargetTrackerInternal::add ( (TargetAttributeInternal & ) attribute, callback ) ; }

	// Allows to reboot the target
	void softwareReboot() 
		{ TargetTrackerInternal::softwareReboot () ; }
} ;

//---------------------------------------------------------------------------
//                              TargetAttribute
//---------------------------------------------------------------------------
class TargetAttribute : protected TargetAttributeInternal
{
public:

	TargetAttribute ( int * attribute, const char * name, const char * groupName, TargetAttributeType type  )
		: TargetAttributeInternal ( attribute, name, groupName, type  ){}

	// Name provided for this attribute to the Host (as provided to constructor)
	inline const char * getName () { return TargetAttributeInternal::getName () ; }

	// Type of this attribute (as provided to constructor)
	inline TargetAttributeType getType () { return TargetAttributeInternal::getType () ; }

	// Allows to present to the host attributes with same group together
	inline const char * getGroupName () { return TargetAttributeInternal::getGroupName () ; }

	// Defines if the attribute can be modified by the Host or not
	inline void setReadOnly ( bool mode ) { TargetAttributeInternal::setReadOnly( mode ) ; }
	inline bool isReadOnly () { return TargetAttributeInternal::isReadOnly () ; }

	// Attribute with higher priority will be notified to the host first
	inline void setPriority ( NotificationPriority priority ) { TargetAttributeInternal::setPriority ( priority ) ; }
	inline NotificationPriority getPriority () { return TargetAttributeInternal::getPriority () ; }

	// register user callback upon value changed by host
	void registerForValueChanged( void (*callback) ( void ) ) { TargetAttributeInternal::registerForValueChanged( callback ) ; }
} ;
//---------------------------------------------------------------------------
//                              TT_int32 : NOT PROVIDED IN THIS VERSION
//---------------------------------------------------------------------------
//class TT_int32 : public TargetAttribute
//{
//public:
//	TT_int32( const char * attributeName, const char * groupName = NO_GROUP )
//		: TargetAttribute ( & this->attributeValue, attributeName, groupName, LONG ) {}
//
//	TT_int32 ( long & attribute, const char * attributeName, const char * groupName = NO_GROUP )
//		: TargetAttribute ( &attribute, attributeName, groupName, LONG )  {}
//
//	inline void set( long value ){ TargetAttribute::set( value ) ; }
//	inline long  get () { TargetAttribute::get() ; }
//} ;
//---------------------------------------------------------------------------
//                              TT_int16
//---------------------------------------------------------------------------
class TT_int16 : public TargetAttribute
{
public:
	TT_int16( const char * attributeName, const char * groupName = NO_GROUP )
		: TargetAttribute ( & this->attributeValue, attributeName, groupName, INT ) {}

	TT_int16 ( int & attribute, const char * attributeName, const char * groupName = NO_GROUP )
		: TargetAttribute ( &attribute, attributeName, groupName, INT )  {}

	inline void set ( int value ) { TargetAttribute::set( value ) ; }
	inline int  get () { return TargetAttribute::get() ; }
} ;
//---------------------------------------------------------------------------
//                              TT_int10
//---------------------------------------------------------------------------
class TT_int10 : public TargetAttribute
{
public:
	TT_int10( const char * attributeName, const char * groupName = NO_GROUP )
		: TargetAttribute ( & this->attributeValue, attributeName, groupName, INT_1024 ) {}
	
	TT_int10 ( int & attribute, const char * attributeName, const char * groupName = NO_GROUP )
		: TargetAttribute ( &attribute, attributeName, groupName, INT_1024 )  {}

	inline void set ( int value ) { TargetAttribute::set( value & UINT_1024_MASK ) ; }
	inline int  get () { return TargetAttribute::get() ; }
} ;

//---------------------------------------------------------------------------
//                              TT_int8
//---------------------------------------------------------------------------
class TT_int8 : public TargetAttribute
{
public:
	TT_int8 ( const char * attributeName, const char * groupName = NO_GROUP )
		: TargetAttribute ( & this->attributeValue, attributeName, groupName, INT_256 ) {}

	TT_int8 ( char & attribute, const char * attributeName, const char * groupName = NO_GROUP )
		: TargetAttribute ( (int *) & attribute, attributeName, groupName, INT_256 ) {}

	inline void set ( uint8_t value ) { TargetAttribute::set( (int) value ) ; }
	inline uint8_t get () { return (uint8_t) TargetAttribute::get() ; }
} ;

//---------------------------------------------------------------------------
//                              TT_bool
//---------------------------------------------------------------------------
class TT_bool : public TargetAttribute
{
public:
	TT_bool ( const char * attributeName, const char * groupName = NO_GROUP )
		: TargetAttribute ( & this->attributeValue, attributeName, groupName, BOOLEAN ) {}
	
	TT_bool ( bool & attribute, const char * attributeName, const char * groupName = NO_GROUP )
		: TargetAttribute ( (int *) & attribute, attributeName, groupName, BOOLEAN ) {}

	inline void set( bool value ) { TargetAttribute::set( (bool) value ) ; }
	inline bool get () { return TargetAttribute::get() ; }
} ;

#endif /* TARGETTRACKER_H_ */

