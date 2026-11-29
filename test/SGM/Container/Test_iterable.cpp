/*  SPDX-FileCopyrightText: (c) 2020 Jin-Eon Park <greengb@naver.com> <sigma@gm.gist.ac.kr>
*   SPDX-License-Identifier: MIT License
*/
//========//========//========//========//=======#//========//========//========//========//=======#


#include "SGM/Container/iterable.hpp"
#include "Test_iterable.hpp"

#include <vector>
#include <list>
#include <forward_list>


static void is_iterable_Test()
{
	static_assert
	(	(	sgm::is_iterable< std::vector<int> >::value
		&&	sgm::is_iterable< std::list<int> >::value
		&&	sgm::is_iterable< std::forward_list<int> >::value
		&&	sgm::is_iterable< std::initializer_list<int> >::value
		&&	sgm::is_iterable< int[10] >::value
		)
	,	""
	);
}


static void is_iterator_Test()
{
	using vec_itr_t = std::vector<int>::iterator;
	using list_itr_t = std::list<int>::iterator;
	using flist_itr_t = std::forward_list<int>::iterator;
	
	static_assert
	(	(	sgm::is_iterator<vec_itr_t>::value
		&&	sgm::is_iterator<list_itr_t>::value
		&&	sgm::is_iterator<flist_itr_t>::value
		&&	sgm::is_iterator<int*>::value
		)
	,	""
	);

	static_assert
	(	(	sgm::is_bidirectional_iterator<vec_itr_t>::value
		&&	sgm::is_bidirectional_iterator<list_itr_t>::value
		&&	!sgm::is_bidirectional_iterator<flist_itr_t>::value
		&&	sgm::is_bidirectional_iterator<int*>::value
		)
	,	""
	);

	static_assert
	(	(	sgm::is_random_access_iterator<vec_itr_t>::value
		&&	!sgm::is_random_access_iterator<list_itr_t>::value
		&&	!sgm::is_random_access_iterator<flist_itr_t>::value
		&&	sgm::is_random_access_iterator<int*>::value
		)
	,	""
	);
}


static void Reverse_iterator_Test()
{
	std::vector<int> numbers = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

	auto ritr1 = numbers.rbegin();
	auto ritr2 = sgm::rBegin(numbers);

	for(;  ritr1 != numbers.rend();  ++ritr1,  ++ritr2)
		H2U_ASSERT(*ritr1 == *ritr2);
}


static void Size_Test()
{
	int arr[5] = {0, 1, 2, 3, 4};
	std::vector<int> vec{0, 1, 2, 3, 4};
	std::list<int> li{0, 1, 2, 3, 4};
	std::forward_list<int> fli{0, 1, 2, 3, 4};

	H2U_ASSERT
	(	sgm::Size(arr) == 5
	&&	sgm::Size(vec) == 5
	&&	sgm::Size(li) == 5
	&&	sgm::Size(fli) == 5
	);
}


static void iterator_Wrapper_Test()
{
	using fLitr_t = std::forward_list<int>::iterator;
	using bLitr_t = std::list<int>::iterator;

	static_assert
	(	(	!sgm::is_random_access_iterator<bLitr_t>::value
		&&	sgm::is_bidirectional_iterator<bLitr_t>::value
		&&	!sgm::is_random_access_iterator<fLitr_t>::value
		&&	!sgm::is_bidirectional_iterator<fLitr_t>::value
		&&	sgm::is_iterator<fLitr_t>::value
		)
	,	""
	);


	using reverse_bLitr_t = sgm::Reverse_iterator<bLitr_t>;

	static_assert
	(	(	!sgm::is_random_access_iterator<reverse_bLitr_t>::value
		&&	sgm::is_bidirectional_iterator<reverse_bLitr_t>::value
		)
	,	""
	);


	using move_fLitr_t = sgm::Move_iterator<fLitr_t>;
	using move_bLitr_t = sgm::Move_iterator<bLitr_t>;

	static_assert
	(	(	!sgm::is_random_access_iterator<move_bLitr_t>::value
		&&	sgm::is_bidirectional_iterator<move_bLitr_t>::value
		&&	!sgm::is_random_access_iterator<move_fLitr_t>::value
		&&	!sgm::is_bidirectional_iterator<move_fLitr_t>::value
		&&	sgm::is_iterator<move_fLitr_t>::value
		)
	,	""
	);
}


static void Move_iterator_Std_Container_Test()
{
	using h2u::Specimen;

	using move_vitr_t = sgm::Move_iterator< std::vector<Specimen>::iterator >;
	using move_litr_t = sgm::Move_iterator< std::list<Specimen>::iterator >;
	using move_fLitr_t = sgm::Move_iterator< std::forward_list<Specimen>::iterator >;

	H2U_ASSERT
	(	std::is_constructible< std::vector<Specimen>, move_vitr_t, move_vitr_t >::value
	&&	std::is_constructible< std::vector<Specimen>, move_litr_t, move_litr_t >::value
	&&	std::is_constructible< std::vector<Specimen>, move_fLitr_t, move_fLitr_t >::value
	&&	std::is_constructible< std::list<Specimen>, move_vitr_t, move_vitr_t >::value
	);

	{
		std::vector<Specimen> src{Specimen(1), Specimen(2), Specimen(3)};

		auto const vec = sgm::iterable_cast< std::vector<Specimen> >( sgm::Move(src) );

		H2U_ASSERT
		(	h2u::Are_Equivalent_Ranges( vec, std::initializer_list<int>{1, 2, 3} )
		&&	h2u::Are_All_Equivalent_to(vec, Specimen::State::MOVE_CONSTRUCTION)
		&&	h2u::Are_All_Equivalent_to(src, Specimen::State::MOVE_AWAY)
		);
	}

	using move_cvitr_t = sgm::Move_iterator< std::vector<Specimen>::const_iterator >;

	H2U_ASSERT
	(	sgm::is_Same< decltype(*sgm::Mock<move_cvitr_t const&>()), Specimen const&& >::value
	&&	sgm::is_Same< std::iterator_traits<move_cvitr_t>::reference, Specimen const&& >::value
	&&	sgm::is_Same< decltype(*sgm::Mock<move_vitr_t const&>()), Specimen&& >::value
	);

	{
		std::vector<Specimen> const csrc{Specimen(4), Specimen(5)};

		auto const vec = sgm::iterable_cast< std::vector<Specimen> >( sgm::Move(csrc) );

		H2U_ASSERT
		(	h2u::Are_Equivalent_Ranges( vec, std::initializer_list<int>{4, 5} )
		&&	h2u::Are_All_Equivalent_to(vec, Specimen::State::COPY_CONSTRUCTION)
		&&	h2u::Are_All_Equivalent_to(csrc, Specimen::State::COPY_CONSTRUCTION)
		);
	}
}
//========//========//========//========//=======#//========//========//========//========//=======#


H2U_HOW2USE_TESTS(sgm::test::Test_, iterable, /**/)
{	::is_iterable_Test
,	::is_iterator_Test
,	::Reverse_iterator_Test
,	::Size_Test
,	::iterator_Wrapper_Test
,	::Move_iterator_Std_Container_Test
};