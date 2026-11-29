/*
 * Ring Buffer Module - Homework Test Skeleton
 *
 * test_fresh_state is provided as a worked example. Fill in the remaining
 * 7 ZTEST bodies according to TEST_SPEC.md. Stubs call ztest_test_skip()
 * so the binary builds and runs cleanly before each test is implemented.
 *
 * Run:
 *   west twister -T tests/ring_buf -p native_sim
 */

#include <zephyr/ztest.h>
#include <errno.h>

#include "ring_buf.h"

/*
 * Shared before hook: every suite reinitialises the ring buffer with a
 * capacity of 4 so tests start from a clean, known state. Capacity 4 is
 * enough to exercise FIFO order (push 1, 2, 3) and overflow (full at 4).
 */
static void before(void *f)
{
	ARG_UNUSED(f);
	zassert_equal(rb_init(4), 0, "Buffer initialization must succeed");
}

/*
 * ============================================================================
 * Test Suite: ring_buf_init
 *
 * Initial state and re-initialization behaviour.
 * ============================================================================
 */
ZTEST_SUITE(ring_buf_init, NULL, NULL, before, NULL, NULL);

/* PROVIDED — study this test before writing the rest. */
ZTEST(ring_buf_init, test_fresh_state)
{
	zassert_true(rb_is_empty(), "Fresh buffer must be empty");
	zassert_equal(rb_count(), 0, "Fresh buffer count must be 0");
}

ZTEST(ring_buf_init, test_reinit_clears_state)
{
	zassert_equal(rb_push(99), 0, "Push must succeed");
	zassert_equal(rb_init(4), 0, "Reinitialization must succeed");
	zassert_true(rb_is_empty(), "Reinitialized buffer must be empty");
	zassert_equal(rb_count(), 0, "Reinitialized buffer count must be 0");
}

/*
 * ============================================================================
 * Test Suite: ring_buf_push_pop
 *
 * Single push/pop round-trip, FIFO order, full error path.
 * ============================================================================
 */
ZTEST_SUITE(ring_buf_push_pop, NULL, NULL, before, NULL, NULL);

ZTEST(ring_buf_push_pop, test_single_push_pop)
{
	int value;

	zassert_equal(rb_push(42), 0, "Push must succeed");
	zassert_equal(rb_pop(&value), 0, "Pop must succeed");
	zassert_equal(value, 42, "Popped value must match the pushed value");
	zassert_true(rb_is_empty(), "Buffer must be empty after pop");
}

ZTEST(ring_buf_push_pop, test_fifo_order)
{
	int value;

	for (int expected_value = 1; expected_value <= 3; expected_value++) {
		zassert_equal(rb_push(expected_value), 0, "Push must succeed");
	}

	for (int expected_value = 1; expected_value <= 3; expected_value++) {
		zassert_equal(rb_pop(&value), 0, "Pop must succeed");
		zassert_equal(value, expected_value, "Values must be popped in FIFO order");
	}

	zassert_true(rb_is_empty(), "Buffer must be empty after all pops");
}

ZTEST(ring_buf_push_pop, test_push_full_returns_enospc)
{
	for (int value = 1; value <= 4; value++) {
		zassert_equal(rb_push(value), 0, "Push must succeed until full");
	}

	zassert_true(rb_is_full(), "Buffer must be full");
	zassert_equal(rb_push(99), -ENOSPC, "Push to full buffer must fail with -ENOSPC");
	zassert_equal(rb_count(), 4, "Rejected push must not change the count");
}

/*
 * ============================================================================
 * Test Suite: ring_buf_boundaries
 *
 * Peek semantics and NULL-pointer boundary conditions.
 * ============================================================================
 */
ZTEST_SUITE(ring_buf_boundaries, NULL, NULL, before, NULL, NULL);

ZTEST(ring_buf_boundaries, test_peek_does_not_consume)
{
	int value;

	zassert_equal(rb_push(7), 0, "Push must succeed");
	zassert_equal(rb_peek(&value), 0, "First peek must succeed");
	zassert_equal(value, 7, "First peek must return 7");
	value = 0;
	zassert_equal(rb_peek(&value), 0, "Second peek must succeed");
	zassert_equal(value, 7, "Second peek must return 7");
	zassert_equal(rb_count(), 1, "Peeking must not consume the value");
}

ZTEST(ring_buf_boundaries, test_pop_null_returns_einval)
{
	zassert_equal(rb_pop(NULL), -EINVAL, "Pop with NULL must fail with -EINVAL");
}

ZTEST(ring_buf_boundaries, test_is_full_after_fill)
{
	for (int value = 1; value <= 4; value++) {
		zassert_equal(rb_push(value), 0, "Push must succeed until full");
	}

	zassert_true(rb_is_full(), "Buffer must be full");
	zassert_equal(rb_count(), 4, "Full buffer count must be 4");
}
