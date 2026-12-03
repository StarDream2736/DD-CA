#include "expr.h"
#include "reg.h"
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>

#define MAX_EXPRESSION_DEPTH 128

enum { TOKEN_VALUE = 256, TOKEN_EQ, TOKEN_NE, TOKEN_AND, TOKEN_OR };

typedef struct {
	const char *next;
	int token;
	uint32_t value;
	bool valid;
} Parser;

static const struct {
	const char *text;
	int token;
} operators[] = {
	{"==", TOKEN_EQ}, {"!=", TOKEN_NE}, {"&&", TOKEN_AND}, {"||", TOKEN_OR},
};

static void next_token(Parser *parser) {
	const char *start = parser->next;
	while (isspace((unsigned char)*start)) {
		start++;
	}
	parser->next = start;
	parser->token = *start;
	if (*start == '\0') {
		return;
	}

	if (isdigit((unsigned char)*start)) {
		int base = 10;
		if (start[0] == '0' && (start[1] == 'x' || start[1] == 'X')) {
			base = 16;
			if (!isxdigit((unsigned char)start[2])) {
				parser->valid = false;
				return;
			}
		}
		char *end;
		errno = 0;
		uintmax_t value = strtoumax(start, &end, base);
		parser->valid = errno == 0 && value <= UINT32_MAX;
		parser->token = TOKEN_VALUE;
		parser->value = (uint32_t)value;
		parser->next = end;
		return;
	}

	if (*start == '$') {
		const char *end = start + 1;
		while (isalnum((unsigned char)*end) || *end == '_') {
			end++;
		}
		parser->valid = reg_lookup(start + 1, end - (start + 1), &parser->value);
		parser->token = TOKEN_VALUE;
		parser->next = end;
		return;
	}

	for (size_t i = 0; i < sizeof(operators) / sizeof(operators[0]); i++) {
		if (strncmp(start, operators[i].text, 2) == 0) {
			parser->token = operators[i].token;
			parser->next = start + 2;
			return;
		}
	}
	parser->next = start + 1;
	parser->valid = strchr("()+-*/!", *start) != NULL;
}

static int precedence(int token) {
	switch (token) {
		case TOKEN_OR: return 1;
		case TOKEN_AND: return 2;
		case TOKEN_EQ:
		case TOKEN_NE: return 3;
		case '+':
		case '-': return 4;
		case '*':
		case '/': return 5;
		default: return 0;
	}
}

static uint32_t parse_binary(Parser *parser, int minimum, bool evaluate, unsigned int depth);

static uint32_t parse_operand(Parser *parser, bool evaluate, unsigned int depth) {
	if (!parser->valid || depth >= MAX_EXPRESSION_DEPTH) {
		parser->valid = false;
		return 0;
	}

	int token = parser->token;
	if (token == TOKEN_VALUE) {
		uint32_t value = parser->value;
		next_token(parser);
		return value;
	}
	if (token == '(') {
		next_token(parser);
		uint32_t value = parse_binary(parser, 1, evaluate, depth + 1);
		if (!parser->valid || parser->token != ')') {
			parser->valid = false;
			return 0;
		}
		next_token(parser);
		return value;
	}
	if (token == '!' || token == '+' || token == '-') {
		next_token(parser);
		uint32_t value = parse_operand(parser, evaluate, depth + 1);
		if (token == '!') {
			return value == 0;
		}
		return token == '-' ? 0u - value : value;
	}

	parser->valid = false;
	return 0;
}

static uint32_t apply_operator(Parser *parser, int token, uint32_t left, uint32_t right) {
	switch (token) {
		case '+': return left + right;
		case '-': return left - right;
		case '*': return left * right;
		case '/':
			if (right != 0) {
				return left / right;
			}
			break;
		case TOKEN_EQ: return left == right;
		case TOKEN_NE: return left != right;
		case TOKEN_AND: return left != 0 && right != 0;
		case TOKEN_OR: return left != 0 || right != 0;
	}
	parser->valid = false;
	return 0;
}

static uint32_t parse_binary(Parser *parser, int minimum, bool evaluate, unsigned int depth) {
	uint32_t left = parse_operand(parser, evaluate, depth);
	int priority;
	while (parser->valid && (priority = precedence(parser->token)) >= minimum) {
		int token = parser->token;
		next_token(parser);
		bool evaluate_right = evaluate &&
			(token != TOKEN_AND || left != 0) && (token != TOKEN_OR || left == 0);
		uint32_t right = parse_binary(parser, priority + 1, evaluate_right, depth + 1);
		if (evaluate && parser->valid) {
			left = apply_operator(parser, token, left, right);
		}
	}
	return left;
}

uint32_t expr(const char *text, bool *success) {
	Parser parser = {.next = text, .valid = true};
	next_token(&parser);
	uint32_t value = parse_binary(&parser, 1, true, 0);
	*success = parser.valid && parser.token == '\0';
	return *success ? value : 0;
}
