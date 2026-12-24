#include "u7/expression.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void check(bool condition, const char *what) {
	if (!condition) {
		printf("FAIL %s\n", what);
		failures += 1;
	}
}

static size_t build_record(uint8_t *out, const char *data, size_t data_size,
		uint16_t locals, const uint8_t *code, size_t code_size) {
	size_t payload = 2U + data_size + 6U + code_size;
	u7_write_u16(out, 1U);
	u7_write_u16(out + 2U, (uint16_t) payload);
	u7_write_u16(out + 4U, (uint16_t) data_size);
	memcpy(out + 6U, data, data_size);
	size_t at = 6U + data_size;
	u7_write_u16(out + at, 0U);
	u7_write_u16(out + at + 2U, locals);
	u7_write_u16(out + at + 4U, 0U);
	memcpy(out + at + 6U, code, code_size);
	return 4U + payload;
}

/* L1 = 7 + L0, then return. */
static void test_assignment_tree(void) {
	static const uint8_t code[] = {
		0x1F, 0x07, 0x00,       /* push_word 7   */
		0x21, 0x00, 0x00,       /* push_local L0 */
		0x09,                   /* add           */
		0x12, 0x01, 0x00,       /* pop_local L1  */
		0x25                    /* return        */
	};
	uint8_t record[128];
	size_t size = build_record(record, "x", 2U, 2U, code, sizeof code);

	U7Function function;
	check(u7_parse_function(record, size, 0, &function) == U7_OK, "record parses");

	U7Cfg cfg;
	check(u7_cfg_build(&function, &cfg) == U7_OK, "graph builds");

	U7Lifted lifted;
	check(u7_lift_function(&function, &cfg, NULL, NULL, &lifted) == U7_OK, "lift runs");
	check(lifted.complete && lifted.self_contained, "lifted without placeholders");
	check(lifted.block_count == 1U, "one block");
	check(lifted.blocks[0].statement_count == 2U, "two statements");

	const U7Stmt *assign = lifted.blocks[0].first;
	check(assign != NULL && assign->kind == U7_STMT_ASSIGN_LOCAL && assign->slot == 1,
			"assigns local 1");

	const U7Expr *sum = assign != NULL ? assign->value : NULL;
	check(sum != NULL && sum->kind == U7_EXPR_BINARY && sum->opcode == 0x09U &&
			sum->operand_count == 2U, "value is a sum");
	/* Source order must survive: the constant was pushed first. */
	check(sum != NULL && sum->operands[0]->kind == U7_EXPR_CONSTANT &&
			sum->operands[0]->value == 7, "left operand is the constant");
	check(sum != NULL && sum->operands[1]->kind == U7_EXPR_LOCAL &&
			sum->operands[1]->value == 0, "right operand is the local");

	const U7Stmt *ret = assign != NULL ? assign->next : NULL;
	check(ret != NULL && ret->kind == U7_STMT_RETURN, "then returns");

	u7_lifted_release(&lifted);
	u7_cfg_release(&cfg);
}

/* A block entered carrying a value reports it rather than inventing one. */
static void test_incoming_value_is_reported(void) {
	static const uint8_t code[] = {
		0x12, 0x00, 0x00,       /* pop_local L0 with nothing pushed */
		0x25
	};
	uint8_t record[128];
	size_t size = build_record(record, "x", 2U, 1U, code, sizeof code);

	U7Function function;
	U7Cfg cfg;
	U7Lifted lifted;
	check(u7_parse_function(record, size, 0, &function) == U7_OK, "record parses");
	check(u7_cfg_build(&function, &cfg) == U7_OK, "graph builds");
	check(u7_lift_function(&function, &cfg, NULL, NULL, &lifted) == U7_OK, "lift runs");
	check(lifted.complete, "the block still lifts");
	check(!lifted.self_contained && lifted.consumed_incoming == 1U,
			"one value came from a predecessor");

	u7_lifted_release(&lifted);
	u7_cfg_release(&cfg);
}

static void test_leftover_statements(bool leading) {
	static const uint8_t before_assignment[] = {
		0x1F, 0x07, 0x00,       /* push_word 7  */
		0x1F, 0x0B, 0x00,       /* push_word 11 */
		0x12, 0x00, 0x00,       /* pop_local L0 */
		0x25
	};
	static const uint8_t after_assignment[] = {
		0x1F, 0x0B, 0x00,       /* push_word 11 */
		0x12, 0x00, 0x00,       /* pop_local L0 */
		0x1F, 0x07, 0x00,       /* push_word 7  */
		0x25
	};
	const uint8_t *code = leading ? before_assignment : after_assignment;
	uint8_t record[128];
	size_t size = build_record(record, "", 0U, 1U, code, sizeof before_assignment);
	U7Function function;
	U7Cfg cfg;
	U7Lifted lifted;
	check(u7_parse_function(record, size, 0, &function) == U7_OK, "leftover record parses");
	check(u7_cfg_build(&function, &cfg) == U7_OK, "leftover graph builds");
	check(u7_lift_function(&function, &cfg, NULL, NULL, &lifted) == U7_OK,
			"leftover lift runs");
	check(lifted.complete && lifted.self_contained && lifted.block_count == 1U,
			"leftover lift needs no incoming values");
	check(lifted.blocks[0].statement_count == 3U,
			leading ? "leading leftover counts three statements" :
			"trailing leftover counts three statements");
	const U7Stmt *first = lifted.blocks[0].first;
	const U7Stmt *second = first != NULL ? first->next : NULL;
	const U7Stmt *third = second != NULL ? second->next : NULL;
	const U7Stmt *discard = leading ? first : second;
	const U7Stmt *assign = leading ? second : first;
	check(discard != NULL && discard->kind == U7_STMT_DISCARD &&
			discard->value != NULL && discard->value->kind == U7_EXPR_CONSTANT &&
			discard->value->value == 7 && discard->offset == (leading ? 0U : 6U),
			leading ? "leading discard retains its value and order" :
			"trailing discard retains its value and order");
	check(assign != NULL && assign->kind == U7_STMT_ASSIGN_LOCAL && assign->slot == 0 &&
			assign->value != NULL && assign->value->kind == U7_EXPR_CONSTANT &&
			assign->value->value == 11 && assign->offset == (leading ? 6U : 3U),
			"assignment retains its value and order");
	check(third != NULL && third->kind == U7_STMT_RETURN && third->offset == 9U &&
			third->next == NULL, "return follows both values");
	u7_lifted_release(&lifted);
	u7_cfg_release(&cfg);
}

int main(void) {
	test_assignment_tree();
	test_incoming_value_is_reported();
	test_leftover_statements(true);
	test_leftover_statements(false);
	if (failures == 0) {
		printf("test_expression: all checks passed\n");
	}
	return failures == 0 ? 0 : 1;
}
