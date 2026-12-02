#include "game/konquest_time.h"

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
    int amount;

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
    int amount;
    int months_to_add;

    *result = *current;
    amount = day_of_month - result->day_of_month;
    if (amount < 0) {
        amount += 30;
    }
    add_days_to_time(result, amount);
    amount = day_of_week - result->day_of_week;
    if (amount < 0) {
        amount += 7;
    }
    if (amount & 1) {
        months_to_add = (amount + 7) / 2;
    } else {
        months_to_add = amount / 2;
    }
    add_months_to_time(result, months_to_add);
}

static void find_next_month(
    int month, const KonquestTime* current, KonquestTime* result) {
    int amount;

    *result = *current;
    if (current->month != month) {
        amount = month - result->month;
        if (amount < 0) {
            amount += 12;
        }
        add_months_to_time(result, amount);
        result->day_of_week = (result->year * 3 + result->month * 2) % 7;
        result->day_of_month = 0;
    }
}

static void find_next_day_of_week_in_month(
    int day_of_week, int month, KonquestTime* current,
    KonquestTime* result) {
    int amount;

    *result = *current;
    amount = day_of_week - result->day_of_week;
    if (amount < 0) {
        amount += 7;
    }
    add_days_to_time(result, amount);
    amount = month - result->month;
    if (amount < 0) {
        amount += 12;
    }
    if (amount > 0) {
        amount = 30 - result->day_of_month + (amount - 1) * 30;
        amount = (amount + 6) / 7 * 7;
        result->day_of_month += amount;
        result->day_of_week = (result->day_of_week + amount) % 7;
        if (result->day_of_month >= 30) {
            result->month += result->day_of_month / 30;
            result->day_of_month %= 30;
            if (result->month >= 12) {
                result->year += result->month / 12;
                result->month %= 12;
            }
        }
    }
}

static void find_next_day_of_month_in_month(
    int day_of_month, int month, const KonquestTime* current,
    KonquestTime* result) {
    int amount;

    *result = *current;
    amount = day_of_month - result->day_of_month;
    if (amount < 0) {
        amount += 30;
    }
    add_days_to_time(result, amount);
    amount = month - result->month;
    if (amount < 0) {
        amount += 12;
    }
    add_months_to_time(result, amount);
}

static void find_next_day_of_week_and_day_of_month_in_month(
    int day_of_week, int day_of_month, int month,
    KonquestTime* current, KonquestTime* result) {
    int amount;
    int years_to_add;

    *result = *current;
    amount = day_of_month - result->day_of_month;
    if (amount < 0) {
        amount += 30;
    }
    add_days_to_time(result, amount);
    amount = month - result->month;
    if (amount < 0) {
        amount += 12;
    }
    add_months_to_time(result, amount);
    amount = day_of_week - result->day_of_week;
    if (amount < 0) {
        amount += 7;
    }
    if (amount % 3 == 2) {
        years_to_add = (amount + 7) / 3;
    } else if (amount % 3 == 1) {
        years_to_add = (amount + 14) / 3;
    } else {
        years_to_add = amount / 3;
    }
    result->year += years_to_add;
    result->day_of_week = (result->day_of_week + years_to_add * 3) % 7;
}

static int find_a_year(
    int year, const KonquestTime* current, KonquestTime* result) {
    int success;

    *result = *current;
    if (year < result->year) {
        success = 0;
    } else if (year == result->year) {
        success = 1;
    } else {
        result->year = year;
        result->month = 0;
        result->day_of_week = (year * 3) % 7;
        result->day_of_month = 0;
        success = 1;
    }
    return success;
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
        int first_day_weekday_offset = year * 3;

        first_day.year = year;
        first_day.month = 0;
        first_day.day_of_month = 0;
        first_day.day_of_week = first_day_weekday_offset % 7;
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

        first_day.year = year;
        first_day.month = 0;
        first_day.day_of_month = 0;
        first_day.day_of_week = year * 3 % 7;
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

        first_day.year = year;
        first_day.month = 0;
        first_day.day_of_month = 0;
        first_day.day_of_week = (year * 3) % 7;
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

int calc_next_occurrence_of_event(
    KonquestTime* result, KonquestTime* event_time,
    KonquestTime* current) {
    KonquestTime next;
    unsigned int specified;
    int event_is_later;

    if (result == 0 || current == 0 || event_time == 0) {
        return 0;
    }

    next = *current;
    if (event_time->hour > next.hour) {
        event_is_later = 1;
    } else if (event_time->hour == next.hour &&
               event_time->minute > next.minute) {
        event_is_later = 1;
    } else {
        event_is_later = 0;
    }
    if (event_is_later == 0) {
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
        return find_a_year(event_time->year, &next, result) != 0;
    case 2:
        find_next_month(event_time->month, &next, result);
        return 1;
    case 3:
        return find_month_in_a_year(
                   event_time->month, event_time->year, &next, result) != 0;
    case 4:
        find_next_day_of_week(event_time->day_of_week, &next, result);
        return 1;
    case 5:
        return find_next_day_of_week_in_a_year(
                   event_time->day_of_week, event_time->year, &next,
                   result) != 0;
    case 6:
        find_next_day_of_week_in_month(
            event_time->day_of_week, event_time->month, &next, result);
        return 1;
    case 7:
        return find_next_day_of_week_and_month_in_a_year(
                   event_time->day_of_week, event_time->month,
                   event_time->year, &next, result) != 0;
    case 8:
        find_next_day_of_month(event_time->day_of_month, &next, result);
        return 1;
    case 9:
        return find_next_day_of_month_in_a_year(
                   event_time->day_of_month, event_time->year, &next,
                   result) != 0;
    case 10:
        find_next_day_of_month_in_month(
            event_time->day_of_month, event_time->month, &next, result);
        return 1;
    case 11:
        return find_next_day_of_month_and_month_in_a_year(
                   event_time->day_of_month, event_time->month,
                   event_time->year, &next, result) != 0;
    case 12:
        find_next_day_of_week_and_day_of_month(
            event_time->day_of_week, event_time->day_of_month, &next,
            result);
        return 1;
    case 13:
        return find_next_day_of_week_and_day_of_month_in_a_year(
                   event_time->day_of_week, event_time->day_of_month,
                   event_time->year, &next, result) != 0;
    case 14:
        find_next_day_of_week_and_day_of_month_in_month(
            event_time->day_of_week, event_time->day_of_month,
            event_time->month, &next, result);
        return 1;
    case 15:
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
    unsigned int specificity_a;
    unsigned int specificity_b;

    specificity_a = calc_priority_value_for_event(&event_a->time);
    specificity_b = calc_priority_value_for_event(&event_b->time);
    if (specificity_a > specificity_b) {
        return 1;
    }
    return specificity_b <= specificity_a;
}

static KonquestTimedEvent* which_event_is_more_recent(
    const KonquestTime* current, KonquestTimedEvent* event_a,
    KonquestTimedEvent* event_b) {
    int delta_a;
    int delta_b;
    unsigned int specificity_a;
    unsigned int specificity_b;
    int a_more_recent;

    if (event_a == 0) {
        return event_b;
    }
    if (event_b == 0) {
        return event_a;
    }

    delta_a = current->hour - event_a->time.hour;
    if (delta_a < 0) {
        delta_a += 24;
    } else if (delta_a == 0 && current->minute < event_a->time.minute) {
        delta_a += 24;
    }

    delta_b = current->hour - event_b->time.hour;
    if (delta_b < 0) {
        delta_b += 24;
    } else if (delta_b == 0 && current->minute < event_b->time.minute) {
        delta_b += 24;
    }

    if (delta_a < delta_b) {
        return event_a;
    }
    if (delta_b < delta_a) {
        return event_b;
    }
    if (event_a->time.minute > event_b->time.minute) {
        return event_a;
    }
    if (event_b->time.minute > event_a->time.minute) {
        return event_b;
    }
    specificity_a = calc_priority_value_for_event(&event_a->time);
    specificity_b = calc_priority_value_for_event(&event_b->time);
    if (specificity_a > specificity_b) {
        a_more_recent = 1;
    } else if (specificity_b > specificity_a) {
        a_more_recent = 0;
    } else {
        a_more_recent = 1;
    }
    if (a_more_recent != 0) {
        return event_a;
    }
    return event_b;
}

KonquestTimedEvent* npc_which_event_is_more_recent(
    const KonquestTime* current, KonquestTimedEvent* event_a,
    KonquestTimedEvent* event_b) {
    if (which_event_is_more_recent(current, event_a, event_b) == event_a) {
        return event_a;
    }
    return event_b;
}

int is_valid_event_time(const KonquestTime* time) {
    if (calc_priority_value_for_event(time) == 0xF) {
        return 0;
    }
    return time->hour != -1;
}
