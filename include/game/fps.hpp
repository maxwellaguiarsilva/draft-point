//	
//	SPDX-FileCopyrightText: 2026 Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
//	SPDX-License-Identifier: GPL-3.0-or-later
//	


#pragma once
#ifndef header_guard_602704350
#define header_guard_602704350


#include <sak/sak.hpp>
#include <chrono>
#include <thread>


namespace game {


__using( ::std::chrono::, duration_cast, high_resolution_clock, microseconds )
__using( ::std::this_thread::, sleep_for )

__using_alias( ::std::chrono::high_resolution_clock::, time_point )


class fps final
{
public:
	explicit fps( const int frames_per_second = 60 )
		:m_start_time{ now( ) }
	{
		limit( frames_per_second );
	}

	delete_copy_move_ctc( fps );

	auto limit( const int frames_per_second ) -> void
	{
		ensure( between( frames_per_second, 1, 300 ), "the fps limit must be between 1 and 300!" );
		m_limit = frames_per_second;
	}

	auto compute( ) -> int
	{
		const auto end_time = now( );
		auto frame_time = duration_cast< microseconds >( end_time - m_start_time );

		const auto target_frame_time = microseconds{ microseconds_per_second } / ( enable ? m_limit : microseconds_per_second );

		if( frame_time < target_frame_time )
		{
			sleep_for( target_frame_time - frame_time );
			frame_time = target_frame_time;
		}

		m_start_time = now( );

		return	( frame_time.count( ) > 0 ) ? ( microseconds_per_second / frame_time.count( ) ) : m_limit;
	}

	//	deliberate public api member, so it carries no m_ prefix and no accessor pair
	bool enable = true;

private:
	static auto now( ) noexcept -> time_point { return high_resolution_clock::now( ); }
	static constexpr int microseconds_per_second = 1000000;

	int		m_limit;
	time_point	m_start_time;

};


}


#endif


