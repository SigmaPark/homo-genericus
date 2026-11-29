/*  SPDX-FileCopyrightText: (c) 2019 Jin-Eon Park <greengb@naver.com> <sigma@gm.gist.ac.kr>
*   SPDX-License-Identifier: MIT License
*/
//========//========//========//========//=======#//========//========//========//========//=======#


#include "SGM/FP/Countable.hpp"
#include "SGM/FP/High_Templar.hpp"
#include "Test_High_Templar.hpp"
#include <forward_list>
#include <memory>
#include <vector>


using h2u::Specimen;
using h2u::Are_Equivalent_Ranges;


class Testing_Allocator : public sgm::Allocator<Specimen>
{
public:
	Testing_Allocator(int& count) : Allocator<Specimen>(), _pcount(&count){}

public:
	using value_type = Specimen;
	using pointer = value_type*;
	using const_pointer = value_type const*;
	using void_pointer = void*;
	using const_void_pointer = void const*;
	using size_type = std::size_t;
	using difference_type = std::ptrdiff_t;

	void construct(Specimen* p, Specimen val)
	{
		++*_pcount,  Allocator<Specimen>::construct(p, val);  
	}

	void destroy(Specimen* p){  --*_pcount;  Allocator<Specimen>::destroy(p);  }

private:
	int* _pcount;
};


class Specimen_Copy_Counter : public h2u::Specimen_Logger
{
public:
	int copies = 0;

	void log(std::wstring const& log_message) override
	{
		if(log_message == L"copy_construction" || log_message == L"copy_assignment")
		{
			++copies;
		}
	}
};
//--------//--------//--------//--------//-------#//--------//--------//--------//--------//-------#


static void Countable_Test()
{
	H2U_ASSERT
	(	Are_Equivalent_Ranges
		(	sgm::Countable<int>(5)
		,	std::initializer_list<int>{0, 1, 2, 3, 4}
		)
	&&	Are_Equivalent_Ranges
		(	sgm::Countable<int>(5, 1)
		,	std::initializer_list<int>{1, 2, 3, 4, 5}
		)
	);

	{
		auto const seq = sgm::Countable<int>(5);
		auto const rseq_arr = sgm::Array<int>(seq.rbegin(), seq.rend());
	
		H2U_ASSERT
		(	Are_Equivalent_Ranges
			(	rseq_arr
			,	std::initializer_list<int>{4, 3, 2, 1, 0}
			)
		);
	}
}


static void Morph_Test()
{
	auto triple_f = [](int x)-> Specimen{  return 3*x;  };
	
	std::initializer_list<Specimen> const answer
	{	Specimen(0), Specimen(3), Specimen(6), Specimen(9), Specimen(12)
	};

	
	H2U_ASSERT
	(	Are_Equivalent_Ranges
		(	sgm::Morph( sgm::Countable<int>(5), triple_f ), answer  
		)
	);
	
	{
		auto itr = answer.begin();

		for(  auto&& x : sgm::Morph( sgm::Countable<int>(5), triple_f )  )
			H2U_ASSERT(x == *itr++);
	}
	{
		auto arr = sgm::Morph( sgm::Countable<int>(5), triple_f ).eval();

		static_assert
		(	sgm::is_Same
			<	decltype(arr), sgm::Array<Specimen, sgm::arrSize::DYNAMIC> 
			>::	value
		,	""
		);

		H2U_ASSERT( Are_Equivalent_Ranges(arr, answer) );
	}
	{
		int count = 0;

		auto arr 
		=	sgm::Morph( sgm::Countable<int>(5), triple_f ).eval( ::Testing_Allocator(count) );

		static_assert
		(	sgm::is_Same
			<	decltype(arr), sgm::Array<Specimen, sgm::arrSize::DYNAMIC, ::Testing_Allocator>
			>::	value
		,	""
		);

		H2U_ASSERT( Are_Equivalent_Ranges(arr, answer) );
		H2U_ASSERT(count == 5);
	}
	{
		auto arr 
		=	sgm::Morph( sgm::Countable<int>(5), triple_f ).eval< sgm::Fork_and_Join_Flag<5> >();

		static_assert
		(	sgm::is_Same< decltype(arr), sgm::Array<Specimen, sgm::arrSize::DYNAMIC> >::value
		,	""
		);

		H2U_ASSERT( Are_Equivalent_Ranges(arr, answer) );
	}
	{
		std::forward_list<int> fLi{0, 1, 2, 3, 4};

		auto arr = sgm::Morph(fLi, triple_f).eval();

		H2U_ASSERT( Are_Equivalent_Ranges(arr, answer) );
	}
#if SGM_CXX_STANDARD >= 2017 && defined(_MSC_VER)
	{
		auto arr 
		=	sgm::Morph( sgm::Countable<int>(5), triple_f )
			.	eval<std::execution::parallel_policy>();

		static_assert
		(	sgm::is_Same< decltype(arr), sgm::Array<Specimen, sgm::arrSize::DYNAMIC> >::value
		,	""
		);

		H2U_ASSERT( Are_Equivalent_Ranges(arr, answer) );
	}
#endif
}


namespace sgm
{
	namespace _function_sequence_test_detail
	{

		struct AA
		{
			int val[5] = {4, 3, 2, 1, 0};
		};
		
		
		template<class HOST>
		struct _iter_functor
		{
			_iter_functor(HOST *p) : _p(p){}
		
			decltype(auto) operator()(size_t const i){  return _p->val[i];  }
		
		private:
			HOST *_p;
		};		

	}
}


static void Function_Sequence_Test()
{
	using namespace sgm::_function_sequence_test_detail;

	AA aa;
	auto fseq = sgm::Morph( sgm::Countable(5), _iter_functor(&aa) );

	for(auto &x : fseq)
		x *= 2;

	H2U_ASSERT
	(	Are_Equivalent_Ranges
		(	aa.val
		,	sgm::Array<int, 5>{8, 6, 4, 2, 0}
		)
	);
}


static void Filter_Test()
{
	auto is_odd_f = [](Specimen const& s)-> bool{  return s.value() % 2 == 1;  };
	auto make_h2u_f = [](int const& x)-> Specimen{  return x;  };

	sgm::Array<Specimen> const inputs
	=	sgm::Morph( sgm::Countable<int>(10), make_h2u_f );

	std::initializer_list<Specimen> const answer
	{	Specimen(1), Specimen(3), Specimen(5), Specimen(7), Specimen(9)
	};

	
	H2U_ASSERT(  Are_Equivalent_Ranges( sgm::Filter(inputs, is_odd_f), answer )  );
	
	{
		auto itr = answer.begin();

		for( auto&& x : sgm::Filter(inputs, is_odd_f) )
			H2U_ASSERT(x == *itr++);
	}
	{
		auto arr = sgm::Filter(inputs, is_odd_f).eval();

		static_assert
		(	sgm::is_Same< decltype(arr), sgm::Array<Specimen, sgm::arrSize::DYNAMIC> >::value
		,	""
		);

		H2U_ASSERT( Are_Equivalent_Ranges(arr, answer) );
	}
	{
		int count = 0;

		auto arr = sgm::Filter(inputs, is_odd_f).eval( ::Testing_Allocator(count) );

		static_assert
		(	sgm::is_Same
			<	decltype(arr), sgm::Array<Specimen, sgm::arrSize::DYNAMIC, ::Testing_Allocator>
			>::	value
		,	""
		);

		H2U_ASSERT( Are_Equivalent_Ranges(arr, answer) );
		H2U_ASSERT(count == 5);		
	}
}


static void Fold_Test()
{
	auto const seq = sgm::Countable<int>(100, 1);
	auto add_f = [](int x1, int x2)-> int{  return x1 + x2;  };
	int const answer = 5050;
	
	H2U_ASSERT
	(	h2u::Are_All_Equivalent_to
		(	std::initializer_list<int>
			{	sgm::Fold(seq, add_f)
			,	sgm::Fold(seq, add_f, 0)
			,	sgm::Fold<sgm::Fork_and_Join_Flag<>>(seq, add_f)
			,	sgm::Fold<sgm::Fork_and_Join_Flag<>>(seq, add_f, 0)
			,	sgm::rFold(seq, add_f)
			,	sgm::rFold(seq, add_f, 0)
			,	sgm::rFold<sgm::Fork_and_Join_Flag<>>(seq, add_f)
			,	sgm::rFold<sgm::Fork_and_Join_Flag<>>(seq, add_f, 0)
			}
		,	answer
		)
	);
}


static void Plait_Test()
{
	using sgm::Array;
	using sgm::Family;
	using h2u::Specimen;

	Array<int> arr_int{1, 3, 5, 7, 9};
	Array<Specimen> arr_h2u{Specimen(0), Specimen(2), Specimen(4), Specimen(6), Specimen(8)};
	std::initializer_list<wchar_t> iL{'a', 'b', 'c', 'd', 'e'};

	auto answer
	=	Array< Family<int, Specimen, wchar_t> >
		{	Family<int, Specimen, wchar_t>(1, Specimen(0), 'a')
		,	Family<int, Specimen, wchar_t>(3, Specimen(2), 'b')
		,	Family<int, Specimen, wchar_t>(5, Specimen(4), 'c')
		,	Family<int, Specimen, wchar_t>(7, Specimen(6), 'd')
		,	Family<int, Specimen, wchar_t>(9, Specimen(8), 'e')
		};

	H2U_ASSERT(  Are_Equivalent_Ranges( sgm::Plait(arr_int, arr_h2u, iL), answer )  );

	{
		int i2 = 1;
		Specimen s2{0};
		wchar_t c2 = 'a';
		

		for( auto&& [i, s, c] : sgm::Plait(arr_int, arr_h2u, iL) )
		{
			H2U_ASSERT(i == i2 && s == s2 && c == c2);

			i2 += 2,  s2.value() += 2,  c2++;
		}
	}
		
}
//--------//--------//--------//--------//-------#//--------//--------//--------//--------//-------#


static void Construct_Test()
{
	{
		auto const vec = sgm::Countable<std::size_t>{5}.construct< std::vector<std::size_t> >();

		H2U_ASSERT
		(	Are_Equivalent_Ranges(vec, std::initializer_list<std::size_t>{0, 1, 2, 3, 4})
		);
	}
	{
		auto triple_f = [](int x)-> Specimen{  return 3*x;  };
		
		std::initializer_list<Specimen> const answer
		{	Specimen(0), Specimen(3), Specimen(6), Specimen(9), Specimen(12)
		};

		auto const vec 
		=	sgm::Morph(sgm::Countable<int>(5), triple_f).construct< std::vector<Specimen> >();
		
		H2U_ASSERT( Are_Equivalent_Ranges(vec, answer) );
	}
	{
		auto is_odd_f = [](Specimen const& s)-> bool{  return s.value() % 2 == 1;  };
		auto make_h2u_f = [](int const& x)-> Specimen{  return x;  };

		auto const inputs
		=	sgm::Morph( sgm::Countable<int>(10), make_h2u_f )
			.	construct< std::vector<Specimen> >();

		std::initializer_list<Specimen> const answer
		{	Specimen(1), Specimen(3), Specimen(5), Specimen(7), Specimen(9)
		};

		auto const filtered
		=	sgm::Filter(inputs, is_odd_f).construct< std::vector<Specimen> >();

		H2U_ASSERT( Are_Equivalent_Ranges(filtered, answer) );
	}
	{
		std::vector<int> const arr_int{1, 3, 5, 7, 9};
		
		std::vector<Specimen> const arr_h2u
		{	Specimen(0), Specimen(2), Specimen(4), Specimen(6), Specimen(8)
		};

		std::initializer_list<wchar_t> const iL{'a', 'b', 'c', 'd', 'e'};

		auto const answer
		=	std::vector< sgm::Family<int, Specimen, wchar_t> >
			{	sgm::Family<int, Specimen, wchar_t>(1, Specimen(0), 'a')
			,	sgm::Family<int, Specimen, wchar_t>(3, Specimen(2), 'b')
			,	sgm::Family<int, Specimen, wchar_t>(5, Specimen(4), 'c')
			,	sgm::Family<int, Specimen, wchar_t>(7, Specimen(6), 'd')
			,	sgm::Family<int, Specimen, wchar_t>(9, Specimen(8), 'e')
			};

		auto const plait_vec
		=	sgm::Plait(arr_int, arr_h2u, iL)
			.	construct<  std::vector< sgm::Family<int, Specimen, wchar_t> >  >();

		H2U_ASSERT( Are_Equivalent_Ranges(plait_vec, answer) );
	}
}
//--------//--------//--------//--------//-------#//--------//--------//--------//--------//-------#


static void Iterator_Reference_Test()
{
	auto triple_f = [](int x)-> Specimen{  return 3*x;  };
	auto is_odd_f = [](Specimen const& s)-> bool{  return s.value() % 2 == 1;  };

	std::vector<int> const inputs{1, 2, 3};
	std::vector<Specimen> const specimens{Specimen(4), Specimen(5), Specimen(6)};

	auto const morph = sgm::Morph(inputs, triple_f);
	auto const filter = sgm::Filter( sgm::Morph(inputs, triple_f), is_odd_f );
	auto const plait = sgm::Plait(inputs, specimens);

	using morph_itr_t = decltype(morph.begin());
	using filter_itr_t = decltype(filter.begin());
	using plait_itr_t = decltype(plait.begin());

	{
		std::reverse_iterator<morph_itr_t> const ritr( morph.end() );

		H2U_ASSERT(*ritr == Specimen(9));
	}
	{
		std::reverse_iterator<plait_itr_t> const ritr( plait.end() );

		auto const fam = *ritr;

		H2U_ASSERT( std::get<0>(fam) == 3 && std::get<1>(fam) == Specimen(6) );
	}

	H2U_ASSERT
	(	sgm::is_Same< std::iterator_traits<morph_itr_t>::reference, Specimen >::value
	&&	sgm::is_Same< std::iterator_traits<filter_itr_t>::reference, Specimen >::value
	&&	sgm::is_Same
		<	std::iterator_traits<plait_itr_t>::reference, decltype(*plait.begin())
		>::	value
	);
}


static void Count_iterator_Value_Test()
{
	using count_itr_t = sgm::Countable<int>::iterator;

	std::vector<int> const values{10, 20, 30, 40};

	{
		auto const itr = sgm::Countable<int>(5).begin();
		auto&& n = itr[3];

		H2U_ASSERT(n == 3);
	}
	{
		auto const plait = sgm::Plait(sgm::Countable<std::size_t>(4), values);
		auto itr = ++plait.begin();
		auto const fam = *itr++;

		H2U_ASSERT( std::get<0>(fam) == 1 && std::get<1>(fam) == 20 );
	}
	{
		auto itr = sgm::Countable<int>(5).begin();
		auto&& n = *itr;

		++itr;

		H2U_ASSERT(n == 0);
	}
	{
		auto const plait = sgm::Plait(sgm::Countable<std::size_t>(4), values);
		auto itr = plait.begin();
		auto const fam = *itr;

		++itr;

		H2U_ASSERT( std::get<0>(fam) == 0 && std::get<1>(fam) == 10 );
	}

	H2U_ASSERT
	(	sgm::is_Same< decltype(*sgm::Mock<count_itr_t const&>()), int >::value
	&&	sgm::is_Same< decltype(sgm::Mock<count_itr_t const&>()[0]), int >::value
	&&	sgm::is_Same< std::iterator_traits<count_itr_t>::reference, int >::value
	);
}


static void Plait_Length_Mismatch_Test()
{
#ifdef NDEBUG
	std::vector<int> const longer{1, 2, 3, 4, 5}, shorter{10, 20, 30};

	{
		int count = 0, sum = 0;

		for( auto&& [x, y] : sgm::Plait(longer, shorter) )
		{
			++count,  sum += x + y;
		}

		H2U_ASSERT(count == 3 && sum == 66);
	}
	{
		int count = 0, sum = 0;

		for( auto&& [x, y] : sgm::Plait(shorter, longer) )
		{
			++count,  sum += x + y;
		}

		H2U_ASSERT(count == 3 && sum == 66);
	}
	{
		auto const plait = sgm::Plait(longer, shorter);

		H2U_ASSERT(plait.end() - plait.begin() == 3 && plait.begin() - plait.end() == -3);
	}

	using fam_vec_t = std::vector< sgm::Family<int, int> >;

	H2U_ASSERT
	(	sgm::Plait(longer, shorter).construct<fam_vec_t>().size() == 3
	&&	sgm::Plait(shorter, longer).construct<fam_vec_t>().size() == 3
	);
#endif
}


static void Plait_Constness_Test()
{
	using sgm::Family;

	auto make_f = [](int x)-> Specimen{  return x;  };

	std::vector<int> ints{1, 2, 3};
	std::vector<Specimen> specimens{Specimen(4), Specimen(5), Specimen(6)};

	auto const cplait = sgm::cPlait(ints, specimens);
	auto const plait = sgm::Plait(ints, specimens);
	auto mplait = sgm::Plait(ints, specimens);

	auto const value_plait 
	=	sgm::cPlait( ints, sgm::Morph(sgm::Countable<int>(3), make_f), sgm::Countable<int>(3) );

	using int_citr_t = std::vector<int>::const_iterator;
	using specimen_citr_t = std::vector<Specimen>::const_iterator;
	using citr_fam_t = Family<int_citr_t, specimen_citr_t>;

	H2U_ASSERT
	(	sgm::is_Same<decltype(cplait.begin()._itr_fam), citr_fam_t>::value
	&&	sgm::is_Same<decltype(plait.begin()._itr_fam), citr_fam_t>::value
	&&	sgm::is_Same<decltype(mplait.cbegin()._itr_fam), citr_fam_t>::value
	);

	H2U_ASSERT
	(	sgm::is_Same< decltype(*cplait.begin()), Family<int const&, Specimen const&> >::value
	&&	sgm::is_Same< decltype(*plait.begin()), Family<int const&, Specimen const&> >::value
	&&	sgm::is_Same< decltype(*mplait.cbegin()), Family<int const&, Specimen const&> >::value
	&&	sgm::is_Same< decltype(*mplait.begin()), Family<int&, Specimen&> >::value
	);

	H2U_ASSERT
	(	sgm::is_Same< decltype(*value_plait.begin()), Family<int const&, Specimen, int> >::value
	);
}


static void Plait_Random_Access_Test()
{
	std::vector<int> const ints{1, 2, 3, 4};
	std::vector<Specimen> const specimens{Specimen(5), Specimen(6), Specimen(7), Specimen(8)};

	auto const plait = sgm::Plait(ints, specimens);
	auto const itr = plait.begin();
	auto const last = plait.end() - 1;

	H2U_ASSERT
	(	std::get<0>( *(itr + 2) ) == 3 && std::get<1>( *(itr + 2) ) == Specimen(7)
	&&	std::get<0>(itr[3]) == 4 && std::get<1>(itr[3]) == Specimen(8)
	&&	std::get<0>( *std::next(itr, 1) ) == 2
	&&	std::get<0>(*last) == 4 && last - itr == 3
	);

	{
		auto itr2 = itr;

		itr2 += 3,  itr2 -= 1;

		H2U_ASSERT( std::get<0>(*itr2) == 3 && std::get<1>(*itr2) == Specimen(7) );
	}

	H2U_ASSERT(  std::get<0>( sgm::Plait(sgm::Countable<int>(4), ints).begin()[2] ) == 2  );
}


static void Plait_Copy_Test()
{
	std::vector<int> ints{1, 2, 3};
	std::vector<Specimen> specimens{Specimen(4), Specimen(5), Specimen(6)};

	auto plait = sgm::Plait(ints, specimens);
	auto cplait = sgm::cPlait(ints, specimens);
	auto const const_plait = sgm::Plait(ints, specimens);
	auto owning_plait = sgm::Plait( ints, std::vector<Specimen>(specimens) );

	auto plait2 = plait;
	auto cplait2 = cplait;
	auto const_plait2 = const_plait;
	auto owning_plait2 = owning_plait;

	std::get<1>( *owning_plait.begin() ) = Specimen(-4);

	H2U_ASSERT
	(	Are_Equivalent_Ranges(plait2, plait) && Are_Equivalent_Ranges(cplait2, cplait)
	&&	Are_Equivalent_Ranges(const_plait2, const_plait)
	&&	std::get<1>( *owning_plait2.begin() ) == Specimen(4)
	);

	auto single = sgm::Plait(ints);
	auto single2 = single;

	H2U_ASSERT( std::get<0>(*single2.begin()) == 1 && single2.size() == 3 );
}


static void Filter_Const_Function_Test()
{
	std::vector<int> const values{1, 2, 3, 4, 5};

	auto const filter = sgm::Filter( values, [](int x)-> bool{  return x % 2 == 1;  } );

	int sum = 0, rsum = 0;

	for(int const x : filter)
	{
		sum += x;
	}

	for(auto itr = filter.rbegin();  itr != filter.rend();  ++itr)
	{
		rsum = 10*rsum + *itr;
	}

	auto const vec
	=	sgm::Filter( values, [](int x)-> bool{  return x % 2 == 1;  } )
		.	construct< std::vector<int> >();

	H2U_ASSERT(  sum == 9 && rsum == 531 && vec == std::vector<int>{1, 3, 5}  );
}


static void Construct_Move_Test()
{
	auto is_odd_f = [](Specimen const& s)-> bool{  return s.value() % 2 == 1;  };

	std::vector<Specimen> owned{Specimen(1), Specimen(2), Specimen(3)}, borrowed = owned;

	::Specimen_Copy_Counter counter;

	{
		h2u::Specimen_Log_Guard const guard(counter);

		auto const filtered
		=	sgm::Filter( sgm::Move(owned), is_odd_f ).construct< std::vector<Specimen> >();

		H2U_ASSERT(  Are_Equivalent_Ranges( filtered, std::initializer_list<int>{1, 3} )  );
	}

	H2U_ASSERT(counter.copies == 0);

	{
		std::vector<Specimen> src{Specimen(4), Specimen(5)};

		::Specimen_Copy_Counter counter2;
		h2u::Specimen_Log_Guard const guard(counter2);

		auto const morphed
		=	sgm::Morph( sgm::Move(src), [](Specimen& s)-> Specimen&{  return s;  } )
			.	construct< std::vector<Specimen> >();

		H2U_ASSERT
		(	Are_Equivalent_Ranges( morphed, std::initializer_list<int>{4, 5} )
		&&	counter2.copies == 0
		);
	}
	{
		std::vector< std::unique_ptr<int> > src;

		src.push_back( std::make_unique<int>(1) ),  src.push_back( std::make_unique<int>(2) );

		auto const filtered
		=	sgm::Filter
			(	sgm::Move(src), [](std::unique_ptr<int> const& p)-> bool{  return *p == 2;  }
			)
			.	construct<  std::vector< std::unique_ptr<int> >  >();

		H2U_ASSERT(filtered.size() == 1 && *filtered.front() == 2);
	}
	{
		auto const filtered
		=	sgm::Filter(borrowed, is_odd_f).construct< std::vector<Specimen> >();

		H2U_ASSERT
		(	Are_Equivalent_Ranges( filtered, std::initializer_list<int>{1, 3} )
		&&	Are_Equivalent_Ranges( borrowed, std::initializer_list<int>{1, 2, 3} )
		&&	h2u::Are_All_True
			(	borrowed
			,	[](Specimen const& s)-> bool{  return s != Specimen::State::MOVE_AWAY;  }
			)
		);
	}
}


static void Plait_Value_Component_Test()
{
	auto make_f = [](int x)-> Specimen{  return x;  };
	auto make_ptr_f = [](int x)-> std::unique_ptr<int>{  return std::make_unique<int>(x);  };

	std::vector<int> const ints{1, 2, 3};

	::Specimen_Copy_Counter counter;

	{
		h2u::Specimen_Log_Guard const guard(counter);

		auto const fams
		=	sgm::Plait( ints, sgm::Morph(sgm::Countable<int>(3), make_f) )
			.	construct<  std::vector< sgm::Family<int, Specimen> >  >();

		H2U_ASSERT
		(	fams.size() == 3 && std::get<0>(fams[2]) == 3 && std::get<1>(fams[2]) == Specimen(2)
		);
	}

	H2U_ASSERT(counter.copies == 0);

	{
		auto const fams
		=	sgm::Plait( ints, sgm::Morph(sgm::Countable<int>(3), make_ptr_f) )
			.	construct<   std::vector<  sgm::Family< int, std::unique_ptr<int> >  >   >();

		H2U_ASSERT( fams.size() == 3 && *std::get<1>(fams[1]) == 1 );
	}
}


static void Plait_Value_Type_Test()
{
	std::vector<int> ints{1, 2, 3};
	std::vector<Specimen> specimens{Specimen(4), Specimen(5), Specimen(6)};

	auto plait = sgm::Plait(ints, specimens);

	using plait_t = decltype(plait);
	using value_t = sgm::Family<int, Specimen>;

	H2U_ASSERT
	(	sgm::is_Same<plait_t::value_type, value_t>::value
	&&	sgm::is_Same< std::iterator_traits<plait_t::iterator>::value_type, value_t >::value
	&&	sgm::is_Same< std::iterator_traits<plait_t::const_iterator>::value_type, value_t >::value
	);

	{
		auto arr = plait.eval<sgm::None>();

		std::get<1>(arr[0]) = Specimen(-4);

		H2U_ASSERT
		(	arr.size() == 3 && std::get<0>(arr[2]) == 3 && std::get<1>(arr[2]) == Specimen(6)
		&&	std::get<1>(arr[0]) == Specimen(-4) && specimens[0] == Specimen(4)
		);
	}
	{
		auto const arr = sgm::Plait( std::vector<Specimen>(specimens), ints ).eval<sgm::None>();

		H2U_ASSERT
		(	arr.size() == 3 && std::get<0>(arr[1]) == Specimen(5) && std::get<1>(arr[1]) == 2
		);
	}
	{
		auto const arr = sgm::cPlait(ints, specimens).eval< sgm::Fork_and_Join_Flag<2> >();

		H2U_ASSERT
		(	arr.size() == 3 && std::get<0>(arr[2]) == 3 && std::get<1>(arr[2]) == Specimen(6)
		);
	}
}
//========//========//========//========//=======#//========//========//========//========//=======#


H2U_HOW2USE_TESTS(sgm::test::Test_, High_Templar, /**/)
{	::Countable_Test
,	::Morph_Test
,	::Function_Sequence_Test
,	::Filter_Test
,	::Fold_Test
,	::Plait_Test
,	::Construct_Test
,	::Iterator_Reference_Test
,	::Count_iterator_Value_Test
,	::Plait_Length_Mismatch_Test
,	::Plait_Constness_Test
,	::Plait_Random_Access_Test
,	::Plait_Copy_Test
,	::Filter_Const_Function_Test
,	::Construct_Move_Test
,	::Plait_Value_Component_Test
,	::Plait_Value_Type_Test
};