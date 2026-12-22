#include "game/konquest_time.h"
#include "runtime/stripped_debug.h"

void add_years_to_time(KonquestTime* time, int years) {
    time->year += years;
    time->day_of_week = (time->day_of_week + years * 3) % 7;
}

void add_months_to_time(KonquestTime* time, int months) {
    time->month += months;
    time->day_of_week = (time->day_of_week + months * 2) % 7;
    if (time->month >= 12) {
        time->year += time->month / 12;
        time->month %= 12;
    }
}

void increment_day(KonquestTime* time) {
    ++time->day_of_week;
    if (time->day_of_week >= 7) {
        time->day_of_week = 0;
    }
    ++time->day_of_month;
    if (time->day_of_month >= 30) {
        time->day_of_month = 0;
        ++time->month;
        if (time->month >= 12) {
            time->month = 0;
            ++time->year;
        }
    }
}

void add_days_to_time(KonquestTime* time, int days) {
    time->day_of_month += days;
    time->day_of_week = (time->day_of_week + days) % 7;
    if (time->day_of_month >= 30) {
        time->month += time->day_of_month / 30;
        time->day_of_month %= 30;
        if (time->month >= 12) {
            time->year += time->month / 12;
            time->month %= 12;
        }
    }
}

void add_hours_to_time(KonquestTime* time, int hours) {
    time->hour += hours;
    if (time->hour >= 24) {
        add_days_to_time(time, time->hour / 24);
        time->hour %= 24;
    }
}

void add_minutes_to_time(KonquestTime* time, int minutes) {
    time->minute += minutes;
    if (time->minute >= 60) {
        add_hours_to_time(time, time->minute / 60);
        time->minute %= 60;
    }
}

static void find_next_day_of_week(
    int day_of_week, const KonquestTime* current, KonquestTime* result) {
    int amount = 0;

    *result = *current;
    amount = day_of_week - result->day_of_week;
    if (amount < 0) {
        amount += 7;
    }
    add_days_to_time(result, amount);
}

static void find_next_day_of_month(
    int day_of_month, const KonquestTime* current, KonquestTime* result) {
    int amount;

    *result = *current;
    amount = day_of_month - result->day_of_month;
    if (amount < 0) {
        amount += 30;
    }
    add_days_to_time(result, amount);
}

static void find_next_day_of_week_and_day_of_month(
    int day_of_week, int day_of_month, const KonquestTime* current,
    KonquestTime* result) {
    int days_to_add;
    int weekday_offset;
    int num_months_to_add;

    *result = *current;
    days_to_add = day_of_month - result->day_of_month;
    if (days_to_add < 0) {
        days_to_add += 30;
    }
    add_days_to_time(result, days_to_add);
    weekday_offset = day_of_week - result->day_of_week;
    if (weekday_offset < 0) {
        weekday_offset += 7;
    }
    if (weekday_offset & 1) {
        num_months_to_add = (weekday_offset + 7) / 2;
    } else {
        num_months_to_add = weekday_offset / 2;
    }
    add_months_to_time(result, num_months_to_add);
}

static void find_next_month(
    int month, const KonquestTime* current, KonquestTime* result) {
    int amount;

    *result = *current;
    if (current->month == month) {
        return;
    }
    amount = month - result->month;
    if (amount < 0) {
        amount += 12;
    }
    add_months_to_time(result, amount);
    result->day_of_week = (result->year * 3 + result->month * 2) % 7;
    result->day_of_month = 0;
}

static void find_next_day_of_week_in_month(
    int day_of_week, int month, KonquestTime* current,
    KonquestTime* result) {
    int weekday_offset;
    int months_to_add;
    int days_to_next_month;
    int total_days;

    *result = *current;
    weekday_offset = day_of_week - result->day_of_week;
    if (weekday_offset < 0) {
        weekday_offset += 7;
    }
    add_days_to_time(result, weekday_offset);
    months_to_add = month - result->month;
    if (months_to_add < 0) {
        months_to_add += 12;
    }
    if (months_to_add > 0) {
        days_to_next_month = 30 - result->day_of_month;
        total_days = days_to_next_month + (months_to_add - 1) * 30;
        total_days = (total_days + 6) / 7 * 7;
        add_days_to_time(result, total_days);
    }
}

static void find_next_day_of_month_in_month(
    int day_of_month, int month, const KonquestTime* current,
    KonquestTime* result) {
    int days_to_add;
    int months_to_add;

    *result = *current;
    days_to_add = day_of_month - result->day_of_month;
    if (days_to_add < 0) {
        days_to_add += 30;
    }
    add_days_to_time(result, days_to_add);
    months_to_add = month - result->month;
    if (months_to_add < 0) {
        months_to_add += 12;
    }
    add_months_to_time(result, months_to_add);
}

static void find_next_day_of_week_and_day_of_month_in_month(
    int day_of_week, int day_of_month, int month,
    KonquestTime* current, KonquestTime* result) {
    int num_days;
    int months_to_go;
    int days_until_weekday;
    int remainder;
    int years_to_go;

    *result = *current;
    num_days = day_of_month - result->day_of_month;
    if (num_days < 0) {
        num_days += 30;
    }
    add_days_to_time(result, num_days);
    months_to_go = month - result->month;
    if (months_to_go < 0) {
        months_to_go += 12;
    }
    add_months_to_time(result, months_to_go);
    days_until_weekday = day_of_week - result->day_of_week;
    if (days_until_weekday < 0) {
        days_until_weekday += 7;
    }
    remainder = days_until_weekday % 3;
    if (remainder == 2) {
        years_to_go = (days_until_weekday + 7) / 3;
    } else if (remainder == 1) {
        years_to_go = (days_until_weekday + 14) / 3;
    } else {
        years_to_go = days_until_weekday / 3;
    }
    add_years_to_time(result, years_to_go);
}

static int find_a_year(
    int year, const KonquestTime* current, KonquestTime* result) {
    *result = *current;
    if (year < result->year) {
        return 0;
    }
    if (year == result->year) {
        return 1;
    }
    result->year = year;
    result->month = 0;
    result->day_of_week = (year * 3) % 7;
    result->day_of_month = 0;
    return 1;
}

static int find_next_day_of_week_in_a_year(
    int day_of_week, int year, KonquestTime* current,
    KonquestTime* result) {
    int amount;

    *result = *current;
    if (year < result->year) {
        return 0;
    }

    if (year == result->year) {
        amount = day_of_week - result->day_of_week;
        if (amount < 0) {
            amount += 7;
        }
        add_days_to_time(result, amount);
        if (result->year != year) {
            return 0;
        }
    } else {
        int initial_day_of_week = (year * 3) % 7;

        result->year = year;
        result->month = 0;
        result->day_of_month = 0;
        result->day_of_week = initial_day_of_week;
        amount = day_of_week - initial_day_of_week;
        if (amount < 0) {
            amount += 7;
        }
        add_days_to_time(result, amount);
    }
    return 1;
}

static int find_next_day_of_week_and_day_of_month_in_a_year(
    int day_of_week, int day_of_month, int year,
    KonquestTime* current, KonquestTime* result) {
    *result = *current;
    if (year < result->year) {
        return 0;
    }

    if (year == result->year) {
        find_next_day_of_week_and_day_of_month(
            day_of_week, day_of_month, current, result);
        if (result->year != year) {
            return 0;
        }
    } else {
        KonquestTime first_day;
        int day_of_week_of_first_day;

        day_of_week_of_first_day = year * 3 % 7;
        first_day.year = year;
        first_day.month = 0;
        first_day.day_of_month = 0;
        first_day.day_of_week = day_of_week_of_first_day;
        first_day.hour = current->hour;
        first_day.minute = current->minute;

        find_next_day_of_week_and_day_of_month(
            day_of_week, day_of_month, &first_day, result);
    }
    return 1;
}

static int find_next_day_of_month_and_month_in_a_year(
    int day_of_month, int month, int year,
    KonquestTime* current, KonquestTime* result) {
    *result = *current;
    if (year < result->year) {
        return 0;
    }

    if (year == result->year) {
        find_next_day_of_month_in_month(day_of_month, month, current, result);
        if (result->year != year) {
            return 0;
        }
    } else {
        KonquestTime first_day;
        int day_of_week_of_first_day;

        day_of_week_of_first_day = year * 3 % 7;
        first_day.year = year;
        first_day.month = 0;
        first_day.day_of_month = 0;
        first_day.day_of_week = day_of_week_of_first_day;
        first_day.hour = current->hour;
        first_day.minute = current->minute;

        find_next_day_of_month_in_month(
            day_of_month, month, &first_day, result);
    }
    return 1;
}

static int find_next_day_of_week_and_month_in_a_year(
    int day_of_week, int month, int year,
    KonquestTime* current, KonquestTime* result) {
    *result = *current;
    if (year < result->year) {
        return 0;
    }

    if (year == result->year) {
        find_next_day_of_week_in_month(day_of_week, month, current, result);
        if (result->year != year) {
            return 0;
        }
    } else {
        KonquestTime first_day;
        int day_of_week_of_first_day;

        day_of_week_of_first_day = year * 3 % 7;
        first_day.year = year;
        first_day.month = 0;
        first_day.day_of_month = 0;
        first_day.day_of_week = day_of_week_of_first_day;
        first_day.hour = current->hour;
        first_day.minute = current->minute;

        find_next_day_of_week_in_month(day_of_week, month, &first_day, result);
    }
    return 1;
}

static int find_month_in_a_year(
    int month, int year, const KonquestTime* current, KonquestTime* result) {
    *result = *current;
    if (year < result->year) {
        return 0;
    }

    if (year == result->year) {
        find_next_month(month, current, result);
        if (result->year != year) {
            return 0;
        }
    } else {
        result->year = year;
        result->month = month;
        result->day_of_week = (year * 3 + month * 2) % 7;
        result->day_of_month = 0;
    }
    return 1;
}

static int find_next_day_of_month_in_a_year(
    int day_of_month, int year, const KonquestTime* current,
    KonquestTime* result) {
    *result = *current;
    if (year < result->year) {
        return 0;
    }

    if (year == result->year) {
        find_next_day_of_month(day_of_month, current, result);
        if (result->year != year) {
            return 0;
        }
    } else {
        result->year = year;
        result->month = 0;
        result->day_of_week = (year * 3 + day_of_month) % 7;
        result->day_of_month = day_of_month;
    }
    return 1;
}

static unsigned int calc_priority_value_for_event(const KonquestTime* time) {
    unsigned int specified = 0;

    specified |= time->year == -1 ? 0 : 1;
    specified |= time->month == -1 ? 0 : 2;
    specified |= time->day_of_week == -1 ? 0 : 4;
    specified |= time->day_of_month == -1 ? 0 : 8;
    return specified;
}

static int is_hour_and_minute_of_time_a_greater_than_time_b(
    KonquestTime* time_a, KonquestTime* time_b) {
    if (time_a->hour > time_b->hour) {
        return 1;
    }
    if (time_a->hour == time_b->hour && time_a->minute > time_b->minute) {
        return 1;
    }
    return 0;
}

int calc_next_occurrence_of_event(
    KonquestTime* result, KonquestTime* event_time,
    KonquestTime* current) {
    KonquestTime next;
    unsigned int specified;

    if (result == 0 || current == 0 || event_time == 0) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }

    next = *current;
    if (is_hour_and_minute_of_time_a_greater_than_time_b(event_time, &next) == 0) {
        increment_day(&next);
    }
    next.hour = event_time->hour;
    next.minute = event_time->minute;

    specified = calc_priority_value_for_event(event_time);

    switch (specified) {
    case 0:
        *result = next;
        return 1;
    case 1:
        if (find_a_year(event_time->year, &next, result) == 0) {
            return 0;
        }
        return 1;
    case 2:
        find_next_month(event_time->month, &next, result);
        return 1;
    case 3:
        if (find_month_in_a_year(
                event_time->month, event_time->year, &next, result) == 0) {
            return 0;
        }
        return 1;
    case 4:
        find_next_day_of_week(event_time->day_of_week, &next, result);
        return 1;
    case 5:
        if (find_next_day_of_week_in_a_year(
                event_time->day_of_week, event_time->year, &next,
                result) == 0) {
            return 0;
        }
        return 1;
    case 6:
        find_next_day_of_week_in_month(
            event_time->day_of_week, event_time->month, &next, result);
        return 1;
    case 7:
        if (find_next_day_of_week_and_month_in_a_year(
                event_time->day_of_week, event_time->month,
                event_time->year, &next, result) == 0) {
            return 0;
        }
        return 1;
    case 8:
        find_next_day_of_month(event_time->day_of_month, &next, result);
        return 1;
    case 9:
        if (find_next_day_of_month_in_a_year(
                event_time->day_of_month, event_time->year, &next,
                result) == 0) {
            return 0;
        }
        return 1;
    case 10:
        find_next_day_of_month_in_month(
            event_time->day_of_month, event_time->month, &next, result);
        return 1;
    case 11:
        if (find_next_day_of_month_and_month_in_a_year(
                event_time->day_of_month, event_time->month,
                event_time->year, &next, result) == 0) {
            return 0;
        }
        return 1;
    case 12:
        find_next_day_of_week_and_day_of_month(
            event_time->day_of_week, event_time->day_of_month, &next,
            result);
        return 1;
    case 13:
        if (find_next_day_of_week_and_day_of_month_in_a_year(
                event_time->day_of_week, event_time->day_of_month,
                event_time->year, &next, result) == 0) {
            return 0;
        }
        return 1;
    case 14:
        find_next_day_of_week_and_day_of_month_in_month(
            event_time->day_of_week, event_time->day_of_month,
            event_time->month, &next, result);
        return 1;
    case 15:
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    return 0;
}

int is_time_a_greater_than_time_b(
    const KonquestTime* time_a, const KonquestTime* time_b) {
    if (time_a->year > time_b->year) {
        return 1;
    }
    if (time_a->year < time_b->year) {
        return 0;
    }
    if (time_a->month > time_b->month) {
        return 1;
    }
    if (time_a->month < time_b->month) {
        return 0;
    }
    if (time_a->day_of_month > time_b->day_of_month) {
        return 1;
    }
    if (time_a->day_of_month < time_b->day_of_month) {
        return 0;
    }
    if (time_a->hour > time_b->hour) {
        return 1;
    }
    if (time_a->hour < time_b->hour) {
        return 0;
    }
    if (time_a->minute > time_b->minute) {
        return 1;
    }
    return 0;
}

int is_time_a_equal_to_time_b(
    const KonquestTime* time_a, const KonquestTime* time_b) {
    if (time_a->year != time_b->year) {
        return 0;
    }
    if (time_a->month != time_b->month) {
        return 0;
    }
    if (time_a->day_of_month != time_b->day_of_month) {
        return 0;
    }
    if (time_a->hour != time_b->hour) {
        return 0;
    }
    if (time_a->minute != time_b->minute) {
        return 0;
    }
    return 1;
}

int does_event_a_trump_event_b(
    const KonquestTimedEvent* event_a, const KonquestTimedEvent* event_b) {
    unsigned int priority_a;
    unsigned int priority_b;

    priority_a = calc_priority_value_for_event(&event_a->time);
    priority_b = calc_priority_value_for_event(&event_b->time);
    if (priority_a > priority_b) {
        return 1;
    }
    if (priority_b > priority_a) {
        return 0;
    }
    STRIPPED_DEBUG_STATEMENT();
    return 1;
}

static KonquestTimedEvent* which_event_is_more_recent(
    const KonquestTime* current, KonquestTimedEvent* event_a,
    KonquestTimedEvent* event_b) {
    int hour_diff_a;
    int hour_diff_b;

    if (event_a == 0) {
        return event_b;
    }
    if (event_b == 0) {
        return event_a;
    }

    hour_diff_a = current->hour - event_a->time.hour;
    if (hour_diff_a < 0) {
        hour_diff_a += 24;
    } else if (hour_diff_a == 0 && current->minute < event_a->time.minute) {
        hour_diff_a += 24;
    }

    hour_diff_b = current->hour - event_b->time.hour;
    if (hour_diff_b < 0) {
        hour_diff_b += 24;
    } else if (hour_diff_b == 0 && current->minute < event_b->time.minute) {
        hour_diff_b += 24;
    }

    if (hour_diff_a < hour_diff_b) {
        return event_a;
    }
    if (hour_diff_b < hour_diff_a) {
        return event_b;
    }
    if (event_a->time.minute > event_b->time.minute) {
        return event_a;
    }
    if (event_b->time.minute > event_a->time.minute) {
        return event_b;
    }
    if (does_event_a_trump_event_b(event_a, event_b) != 0) {
        return event_a;
    }
    return event_b;
}

KonquestTimedEvent* npc_which_event_is_more_recent(
    const KonquestTime* current, KonquestTimedEvent* event_a,
    KonquestTimedEvent* event_b) {
    KonquestTimedEvent* most_recent_event;

    most_recent_event = which_event_is_more_recent(current, event_a, event_b);
    if (most_recent_event == event_a) {
        return event_a;
    }
    return event_b;
}

int is_valid_event_time(const KonquestTime* time) {
    unsigned int specified;

    specified = calc_priority_value_for_event(time);
    if (specified == 0xF) {
        STRIPPED_DEBUG_STATEMENT();
        return 0;
    }
    if (time->hour == -1) {
        return 0;
    }
    return 1;
}
