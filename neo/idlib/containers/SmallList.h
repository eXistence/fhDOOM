/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company.

This file is part of the Doom 3 GPL Source Code (?Doom 3 Source Code?).

Doom 3 Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/

#pragma once

#include <new>
#include <utility>

/*
===============================================================================

	Small list template
	Stores up to 'size' elements in an internal buffer without allocating any
	memory. Memory is only allocated when the list grows beyond 'size' elements,
	and it is kept until Clear() is called.

	Only the elements [0, Num()) are constructed, the remaining storage is
	uninitialized. A list that was memset to zero is a valid empty list.

===============================================================================
*/

template<class type, int size>
class fhSmallList {
	static_assert( size > 0, "fhSmallList needs room for at least one element" );
	static_assert( alignof( type ) <= 16, "allocated memory is only guaranteed to be 16 byte aligned" );

public:
	fhSmallList();
	fhSmallList( const fhSmallList<type, size> &other );
	fhSmallList( fhSmallList<type, size> &&other );
	~fhSmallList( void );

	fhSmallList<type, size> &operator=( const fhSmallList<type, size> &other );
	fhSmallList<type, size> &operator=( fhSmallList<type, size> &&other );

	void Clear( void );              // destroys all elements and frees allocated memory
	int  Num( void ) const;          // returns number of elements in list
	bool IsEmpty( void ) const;      // returns true if the list has no elements
	int  NumAllocated( void ) const; // returns number of elements there is room for without allocating memory
	void SetNum( int newnum );       // set number of elements in list, new elements are default constructed

	size_t Allocated( void ) const;  // returns total size of allocated memory
	size_t Size( void ) const;       // returns total size of allocated memory including size of list type
	size_t MemoryUsed( void ) const; // returns size of the used elements in the list

	const type &operator[]( int index ) const;
	type       &operator[]( int index );

	type       *Ptr( void );                                    // returns a pointer to the list
	const type *Ptr( void ) const;                              // returns a pointer to the list
	type       &Alloc( void );                                  // returns reference to a new default constructed element at the end of the list
	int         Append( const type &obj );                      // append element
	int         Append( const fhSmallList<type, size> &other ); // append list
	int         AddUnique( const type &obj );                   // add unique element
	int         Insert( const type &obj, int index );           // insert the element at the given index
	int         FindIndex( const type &obj ) const;             // find the index for the given element
	type       *Find( type const &obj ) const;                  // find pointer to the given element
	int         FindNull( void ) const;                         // find the index for the first NULL pointer in the list
	int         IndexOf( const type *obj ) const;               // returns the index for the pointer to an element in the list
	bool        RemoveIndex( int index );                       // remove the element at the given index
	bool        Remove( const type &obj );                      // remove the element
	void        Swap( fhSmallList<type, size> &other );         // swap the contents of the lists
	void        DeleteContents( bool clear );                   // delete the contents of the list

	bool IsLarge() const { return allocated > size; } // returns true if the elements are stored in allocated memory

	//compatibility with STL and range based for loop
	type       *begin() { return Ptr(); }
	type       *end() { return Ptr() + num; }
	const type *begin() const { return Ptr(); }
	const type *end() const { return Ptr() + num; }
	const type *cbegin() const { return Ptr(); }
	const type *cend() const { return Ptr() + num; }

private:
	int num;
	int allocated; // number of elements allocated for, 0 while the elements are stored in buffer
	union {
		type *heap;                                         // allocated element storage, only valid if IsLarge()
		alignas( type ) char buffer[sizeof( type ) * size]; // internal element storage
	};

	void         Grow( int minSize );                        // makes room for at least minSize elements
	void         DestroyElements( void );                    // destroys all elements, but keeps the memory
	void         MoveFrom( fhSmallList<type, size> &other ); // takes over the elements of other, this list must be empty
	static type *AllocStorage( int count );
	static void  FreeStorage( type *storage );
};

/*
================
fhSmallList<type,size>::fhSmallList()
================
*/
template<class type, int size>
ID_INLINE fhSmallList<type, size>::fhSmallList()
	: num( 0 )
	, allocated( 0 ) {
}

/*
================
fhSmallList<type,size>::fhSmallList( const fhSmallList<type,size> &other )
================
*/
template<class type, int size>
ID_INLINE fhSmallList<type, size>::fhSmallList( const fhSmallList<type, size> &other )
	: num( 0 )
	, allocated( 0 ) {
	Append( other );
}

/*
================
fhSmallList<type,size>::fhSmallList( fhSmallList<type,size> &&other )
================
*/
template<class type, int size>
ID_INLINE fhSmallList<type, size>::fhSmallList( fhSmallList<type, size> &&other )
	: num( 0 )
	, allocated( 0 ) {
	MoveFrom( other );
}

/*
================
fhSmallList<type,size>::~fhSmallList
================
*/
template<class type, int size>
ID_INLINE fhSmallList<type, size>::~fhSmallList( void ) {
	Clear();
}

/*
================
fhSmallList<type,size>::operator=( const fhSmallList<type,size> &other )
================
*/
template<class type, int size>
ID_INLINE fhSmallList<type, size> &fhSmallList<type, size>::operator=( const fhSmallList<type, size> &other ) {
	if ( this != &other ) {
		DestroyElements();
		Append( other );
	}
	return *this;
}

/*
================
fhSmallList<type,size>::operator=( fhSmallList<type,size> &&other )
================
*/
template<class type, int size>
ID_INLINE fhSmallList<type, size> &fhSmallList<type, size>::operator=( fhSmallList<type, size> &&other ) {
	if ( this != &other ) {
		Clear();
		MoveFrom( other );
	}
	return *this;
}

/*
================
fhSmallList<type,size>::Clear

Destroys all elements and frees the allocated memory, so the list uses its internal buffer again.
================
*/
template<class type, int size>
ID_INLINE void fhSmallList<type, size>::Clear( void ) {
	DestroyElements();

	if ( IsLarge() ) {
		FreeStorage( heap );
		allocated = 0;
	}
}

/*
================
fhSmallList<type,size>::Num

Returns the number of elements currently contained in the list.
================
*/
template<class type, int size>
ID_INLINE int fhSmallList<type, size>::Num( void ) const {
	return num;
}

/*
================
fhSmallList<type,size>::IsEmpty

Returns true if the list contains no elements.
================
*/
template<class type, int size>
ID_INLINE bool fhSmallList<type, size>::IsEmpty( void ) const {
	return num == 0;
}

/*
================
fhSmallList<type,size>::NumAllocated

Returns the number of elements the list has room for, before it needs to allocate (more) memory.
================
*/
template<class type, int size>
ID_INLINE int fhSmallList<type, size>::NumAllocated( void ) const {
	return IsLarge() ? allocated : size;
}

/*
================
fhSmallList<type,size>::SetNum

Resizes the list to exactly newnum elements. New elements are default constructed, which leaves
POD types uninitialized.
================
*/
template<class type, int size>
ID_INLINE void fhSmallList<type, size>::SetNum( int newnum ) {
	assert( newnum >= 0 );

	if ( newnum > num ) {
		Grow( newnum );
		type *list = Ptr();
		for ( int i = num; i < newnum; i++ ) {
			::new ( static_cast<void *>( list + i ) ) type;
		}
	} else {
		type *list = Ptr();
		for ( int i = newnum; i < num; i++ ) {
			list[i].~type();
		}
	}

	num = newnum;
}

/*
================
fhSmallList<type,size>::Allocated

Returns the size of the memory allocated for elements that don't fit into the internal buffer.
================
*/
template<class type, int size>
ID_INLINE size_t fhSmallList<type, size>::Allocated( void ) const {
	return IsLarge() ? allocated * sizeof( type ) : 0;
}

/*
================
fhSmallList<type,size>::Size
================
*/
template<class type, int size>
ID_INLINE size_t fhSmallList<type, size>::Size( void ) const {
	return sizeof( fhSmallList<type, size> ) + Allocated();
}

/*
================
fhSmallList<type,size>::MemoryUsed
================
*/
template<class type, int size>
ID_INLINE size_t fhSmallList<type, size>::MemoryUsed( void ) const {
	return num * sizeof( type );
}

/*
================
fhSmallList<type,size>::operator[] const
================
*/
template<class type, int size>
ID_INLINE const type &fhSmallList<type, size>::operator[]( int index ) const {
	assert( index >= 0 );
	assert( index < num );

	return Ptr()[index];
}

/*
================
fhSmallList<type,size>::operator[]
================
*/
template<class type, int size>
ID_INLINE type &fhSmallList<type, size>::operator[]( int index ) {
	assert( index >= 0 );
	assert( index < num );

	return Ptr()[index];
}

/*
================
fhSmallList<type,size>::Ptr

Returns a pointer to the beginning of the array. Useful for iterating through the list in loops.
Note: may return the internal buffer or allocated memory, the pointer is invalidated when the list grows.
================
*/
template<class type, int size>
ID_INLINE type *fhSmallList<type, size>::Ptr( void ) {
	if ( IsLarge() ) {
		return heap;
	}
	return reinterpret_cast<type *>( buffer );
}

/*
================
fhSmallList<type,size>::Ptr const
================
*/
template<class type, int size>
ID_INLINE const type *fhSmallList<type, size>::Ptr( void ) const {
	if ( IsLarge() ) {
		return heap;
	}
	return reinterpret_cast<const type *>( buffer );
}

/*
================
fhSmallList<type,size>::Alloc

Returns a reference to a new default constructed element at the end of the list.
================
*/
template<class type, int size>
ID_INLINE type &fhSmallList<type, size>::Alloc( void ) {
	Grow( num + 1 );

	type *element = ::new ( static_cast<void *>( Ptr() + num ) ) type;
	num++;
	return *element;
}

/*
================
fhSmallList<type,size>::Append

Increases the size of the list by one element and copies the supplied data into it.

Returns the index of the new element.
================
*/
template<class type, int size>
ID_INLINE int fhSmallList<type, size>::Append( const type &obj ) {
	if ( num == NumAllocated() ) {
		// obj may be an element of this list, so copy it before the elements are moved
		type copy( obj );
		Grow( num + 1 );
		::new ( static_cast<void *>( Ptr() + num ) ) type( std::move( copy ) );
	} else {
		::new ( static_cast<void *>( Ptr() + num ) ) type( obj );
	}

	num++;
	return num - 1;
}

/*
================
fhSmallList<type,size>::Append

adds the other list to this one

Returns the size of the new combined list
================
*/
template<class type, int size>
ID_INLINE int fhSmallList<type, size>::Append( const fhSmallList<type, size> &other ) {
	// other may be this list, so only access its elements after growing
	const int otherNum = other.num;
	Grow( num + otherNum );

	type       *list = Ptr();
	const type *otherList = other.Ptr();
	for ( int i = 0; i < otherNum; i++ ) {
		::new ( static_cast<void *>( list + num ) ) type( otherList[i] );
		num++;
	}

	return num;
}

/*
================
fhSmallList<type,size>::AddUnique

Adds the data to the list if it doesn't already exist. Returns the index of the data in the list.
================
*/
template<class type, int size>
ID_INLINE int fhSmallList<type, size>::AddUnique( const type &obj ) {
	int index = FindIndex( obj );
	if ( index < 0 ) {
		index = Append( obj );
	}

	return index;
}

/*
================
fhSmallList<type,size>::Insert

Inserts the supplied data at the given index and moves all data following it up by one.
The index is clamped to [0, Num()].

Returns the index of the new element.
================
*/
template<class type, int size>
ID_INLINE int fhSmallList<type, size>::Insert( const type &obj, int index ) {
	if ( index < 0 ) {
		index = 0;
	} else if ( index > num ) {
		index = num;
	}

	// obj may be an element of this list, so copy it before the elements are moved
	type copy( obj );
	Grow( num + 1 );

	type *list = Ptr();
	if ( index == num ) {
		::new ( static_cast<void *>( list + num ) ) type( std::move( copy ) );
	} else {
		::new ( static_cast<void *>( list + num ) ) type( std::move( list[num - 1] ) );
		for ( int i = num - 1; i > index; i-- ) {
			list[i] = std::move( list[i - 1] );
		}
		list[index] = std::move( copy );
	}

	num++;
	return index;
}

/*
================
fhSmallList<type,size>::FindIndex

Searches for the specified data in the list and returns its index.  Returns -1 if the data is not found.
================
*/
template<class type, int size>
ID_INLINE int fhSmallList<type, size>::FindIndex( const type &obj ) const {
	const type *list = Ptr();
	for ( int i = 0; i < num; i++ ) {
		if ( list[i] == obj ) {
			return i;
		}
	}

	// Not found
	return -1;
}

/*
================
fhSmallList<type,size>::Find

Searches for the specified data in the list and returns its address. Returns NULL if the data is not found.
================
*/
template<class type, int size>
ID_INLINE type *fhSmallList<type, size>::Find( type const &obj ) const {
	int i = FindIndex( obj );
	if ( i >= 0 ) {
		return const_cast<type *>( Ptr() + i );
	}

	return NULL;
}

/*
================
fhSmallList<type,size>::FindNull

Searches for a NULL pointer in the list.  Returns -1 if NULL is not found.

NOTE: This function can only be called on lists containing pointers. Calling it
on non-pointer lists will cause a compiler error.
================
*/
template<class type, int size>
ID_INLINE int fhSmallList<type, size>::FindNull( void ) const {
	const type *list = Ptr();
	for ( int i = 0; i < num; i++ ) {
		if ( list[i] == NULL ) {
			return i;
		}
	}

	// Not found
	return -1;
}

/*
================
fhSmallList<type,size>::IndexOf

Takes a pointer to an element in the list and returns the index of the element.
This is NOT a guarantee that the object is really in the list.
Function will assert in debug builds if pointer is outside the bounds of the list,
but remains silent in release builds.
================
*/
template<class type, int size>
ID_INLINE int fhSmallList<type, size>::IndexOf( const type *objptr ) const {
	int index = static_cast<int>( objptr - Ptr() );

	assert( index >= 0 );
	assert( index < num );

	return index;
}

/*
================
fhSmallList<type,size>::RemoveIndex

Removes the element at the specified index and moves all data following the element down to fill in the gap.
The number of elements in the list is reduced by one and the last element is destroyed.
Returns false if the index is outside the bounds of the list.
================
*/
template<class type, int size>
ID_INLINE bool fhSmallList<type, size>::RemoveIndex( int index ) {
	assert( index >= 0 );
	assert( index < num );

	if ( ( index < 0 ) || ( index >= num ) ) {
		return false;
	}

	type *list = Ptr();
	for ( int i = index; i < num - 1; i++ ) {
		list[i] = std::move( list[i + 1] );
	}

	num--;
	list[num].~type();

	return true;
}

/*
================
fhSmallList<type,size>::Remove

Removes the element if it is found within the list and moves all data following the element down to fill in the gap.
The number of elements in the list is reduced by one.  Returns false if the data is not found in the list.
================
*/
template<class type, int size>
ID_INLINE bool fhSmallList<type, size>::Remove( const type &obj ) {
	int index = FindIndex( obj );
	if ( index >= 0 ) {
		return RemoveIndex( index );
	}

	return false;
}

/*
================
fhSmallList<type,size>::Swap

Swaps the contents of two lists. Elements stored in the internal buffer have to be moved, allocated memory
is swapped without moving any elements.
================
*/
template<class type, int size>
ID_INLINE void fhSmallList<type, size>::Swap( fhSmallList<type, size> &other ) {
	if ( this == &other ) {
		return;
	}

	fhSmallList<type, size> temp( std::move( other ) );
	other = std::move( *this );
	*this = std::move( temp );
}

/*
================
fhSmallList<type,size>::DeleteContents

Calls the destructor of all elements in the list.  Conditionally frees up memory used by the list.
Note that this only works on lists containing pointers to objects and will cause a compiler error
if called with non-pointers.  Since the list was not responsible for allocating the object, it has
no information on whether the object still exists or not, so care must be taken to ensure that
the pointers are still valid when this function is called.  Function will set all pointers in the
list to NULL.
================
*/
template<class type, int size>
ID_INLINE void fhSmallList<type, size>::DeleteContents( bool clear ) {
	type *list = Ptr();
	for ( int i = 0; i < num; i++ ) {
		delete list[i];
		list[i] = NULL;
	}

	if ( clear ) {
		Clear();
	}
}

/*
================
fhSmallList<type,size>::Grow

Makes sure there is room for at least minSize elements. When the internal buffer is too small,
the elements are moved to allocated memory. Allocated memory grows by doubling its size.
================
*/
template<class type, int size>
ID_INLINE void fhSmallList<type, size>::Grow( int minSize ) {
	const int numAllocated = NumAllocated();
	if ( minSize <= numAllocated ) {
		return;
	}

	int newAllocated = numAllocated * 2;
	if ( newAllocated < minSize ) {
		newAllocated = minSize;
	}

	type *newList = AllocStorage( newAllocated );
	type *oldList = Ptr();
	for ( int i = 0; i < num; i++ ) {
		::new ( static_cast<void *>( newList + i ) ) type( std::move( oldList[i] ) );
		oldList[i].~type();
	}

	if ( IsLarge() ) {
		FreeStorage( heap );
	}

	heap = newList;
	allocated = newAllocated;
}

/*
================
fhSmallList<type,size>::DestroyElements

Destroys all elements, but keeps the memory.
================
*/
template<class type, int size>
ID_INLINE void fhSmallList<type, size>::DestroyElements( void ) {
	type *list = Ptr();
	for ( int i = 0; i < num; i++ ) {
		list[i].~type();
	}

	num = 0;
}

/*
================
fhSmallList<type,size>::MoveFrom

Takes over the elements of the other list, which is empty afterwards. Allocated memory is taken over
without moving any elements. This list must be empty and must not have allocated memory.
================
*/
template<class type, int size>
ID_INLINE void fhSmallList<type, size>::MoveFrom( fhSmallList<type, size> &other ) {
	assert( num == 0 );
	assert( !IsLarge() );

	if ( other.IsLarge() ) {
		heap = other.heap;
		allocated = other.allocated;
		num = other.num;

		other.num = 0;
		other.allocated = 0;
		return;
	}

	type *list = Ptr();
	type *otherList = other.Ptr();
	for ( int i = 0; i < other.num; i++ ) {
		::new ( static_cast<void *>( list + i ) ) type( std::move( otherList[i] ) );
	}

	num = other.num;
	other.DestroyElements();
}

/*
================
fhSmallList<type,size>::AllocStorage
================
*/
template<class type, int size>
ID_INLINE type *fhSmallList<type, size>::AllocStorage( int count ) {
	assert( count > size );

	type *storage = static_cast<type *>( ::operator new( static_cast<size_t>( count ) * sizeof( type ) ) );
	assert( ( reinterpret_cast<uintptr_t>( storage ) & ( alignof( type ) - 1 ) ) == 0 );

	return storage;
}

/*
================
fhSmallList<type,size>::FreeStorage
================
*/
template<class type, int size>
ID_INLINE void fhSmallList<type, size>::FreeStorage( type *storage ) {
	::operator delete( static_cast<void *>( storage ) );
}
