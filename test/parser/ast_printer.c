#include <stdio.h>
#include "parser/ast.h"

void print_indent(FILE *file, int indent)
{
    for (int i = 0; i < indent; i++)
        fprintf(file, "  ");
}

void print_ast(FILE *file, ASTNode *node, int indent)
{
    if (!node)
    {
        print_indent(file, indent);
        fprintf(file, "(null)\n");
        return;
    }

    print_indent(file, indent);

    switch (node->type)
    {
    case ASTProgram:
        fprintf(file, "Program\n");
        for (int i = 0; i < node->program.count; i++)
            print_ast(file, node->program.statements[i], indent + 1);
        break;

    case AST_NODE_FUNCTION_DECLARATION:
        printf("text='%.*s'", node->original_token.length, node->original_token.start);
        fprintf(file, "FunctionDeclaration: %s\n", node->function_declaration.name ? node->function_declaration.name : "(null)");
        for (int i = 0; i < node->function_declaration.param_count; i++)
        {
            print_indent(file, indent + 1);
            fprintf(file, "Param: %s\n", node->function_declaration.parameters[i] ? node->function_declaration.parameters[i] : "(null)");
        }
        print_ast(file, node->function_declaration.body, indent + 1);
        break;

    case AST_NODE_VARIABLE_DECLARATION:
        fprintf(file, "VariableDeclaration: %s\n", node->variable_declaration.name ? node->variable_declaration.name : "(null)");
        print_ast(file, node->variable_declaration.initializer, indent + 1);
        break;

    case AST_NODE_CALL_EXPR:
        fprintf(file, "CallExpression\n");
        print_ast(file, node->call_expr.callee, indent + 1);
        for (int i = 0; i < node->call_expr.argument_count; i++)
            print_ast(file, node->call_expr.arguments[i], indent + 2);
        break;

    case AST_NODE_LITERAL:
        switch (node->literal.kind)
        {
        case LITERAL_STRING:
            fprintf(file, "Literal (string): \"%s\"\n", node->literal.string_value ? node->literal.string_value : "(null)");
            break;
        case LITERAL_NUMBER:
            fprintf(file, "Literal (number): %lf\n", node->literal.number_value);
            break;
        case LITERAL_BOOL:
            fprintf(file, "Literal (bool): %s\n", node->literal.bool_value ? "true" : "false");
            break;
        case LITERAL_NULL:
            fprintf(file, "Literal: null\n");
            break;
        case LITERAL_NONE:
            fprintf(file, "Literal: none\n");
            break;
        }
        break;

    case AST_NODE_IDENTIFIER:
        fprintf(file, "Identifier: %s\n", node->identifier.name ? node->identifier.name : "(null)");
        break;

    case AST_NODE_ASSIGNMENT_EXPR:
        fprintf(file, "AssignmentExpression\n");
        print_ast(file, node->assignment_expr.target, indent + 1);
        print_ast(file, node->assignment_expr.value, indent + 1);
        break;

    case AST_NODE_BINARY_EXPR:
        fprintf(file, "BinaryExpression\n");
        print_ast(file, node->binary_expr.left, indent + 1);
        print_ast(file, node->binary_expr.right, indent + 1);
        break;

    case AST_NODE_EXPRESSION_STATEMENT:
        fprintf(file, "ExpressionStatement\n");
        print_ast(file, node->expression_statement.expression, indent + 1);
        break;

    case AST_NODE_BLOCK_STATEMENT:
        fprintf(file, "BlockStatement\n");
        for (int i = 0; i < node->block.statement_count; i++)
            print_ast(file, node->block.statements[i], indent + 1);
        break;

    default:
        fprintf(file, "Unhandled AST Node Type: %d\n", node->type);
        break;
    }
}
