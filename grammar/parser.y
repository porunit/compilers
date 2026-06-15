%require "3.2"
%language "c++"
%defines

%define api.namespace {mylang}
%define api.parser.class {Parser}
%define api.value.type variant
%define api.token.constructor
%define parse.assert
%define parse.error verbose
%locations

%param { mylang::Driver& drv }

%code requires {
  #include <string>
  #include <vector>
  #include "ast.hpp"
  namespace mylang { class Driver; }
}

%code {
  #include <utility>
  #include "driver.hpp"

  namespace {
    mylang::SrcLoc sl(const mylang::location& l) {
      return mylang::SrcLoc{l.begin.line, static_cast<int>(l.begin.column)};
    }
    template <class T, class... Args>
    mylang::ExprPtr mkExpr(const mylang::location& loc, Args&&... args) {
      auto node = std::make_unique<T>(std::forward<Args>(args)...);
      node->loc = sl(loc);
      return node;
    }
    template <class T, class... Args>
    mylang::StmtPtr mkStmt(const mylang::location& loc, Args&&... args) {
      auto node = std::make_unique<T>(std::forward<Args>(args)...);
      node->loc = sl(loc);
      return node;
    }
  }
}

%token <double>      NUMBER  "number"
%token <std::string> STRING  "string"
%token <std::string> IDENT   "identifier"

%token VAR "var" FUN "fun" IF "if" ELSE "else" WHILE "while"
       RETURN "return" PRINT "print" TRUE "true" FALSE "false" NIL "nil"

%token PLUS "+" MINUS "-" STAR "*" SLASH "/" PERCENT "%"
%token EQ_EQ "==" BANG_EQ "!=" LT "<" LE "<=" GT ">" GE ">="
%token AND "&&" OR "||" BANG "!" ASSIGN "="

%token LPAREN "(" RPAREN ")" LBRACE "{" RBRACE "}" LBRACKET "[" RBRACKET "]"
%token COMMA "," SEMI ";"

%precedence IFX
%precedence ELSE
%right ASSIGN
%left OR
%left AND
%left EQ_EQ BANG_EQ
%left LT LE GT GE
%left PLUS MINUS
%left STAR SLASH PERCENT
%precedence BANG UMINUS

%nterm <std::vector<mylang::StmtPtr>> declaration_list block
%nterm <mylang::StmtPtr> declaration varDecl funDecl statement
       exprStmt printStmt blockStmt ifStmt whileStmt returnStmt
%nterm <mylang::ExprPtr> expression call primary
%nterm <std::vector<mylang::ExprPtr>> args arg_list
%nterm <std::vector<std::string>> params param_list

%start program

%%

program
  : declaration_list                 { drv.program = std::move($1); }
  ;

declaration_list
  : %empty                           { }
  | declaration_list declaration     { $$ = std::move($1); $$.push_back(std::move($2)); }
  ;

declaration
  : varDecl                          { $$ = std::move($1); }
  | funDecl                          { $$ = std::move($1); }
  | statement                        { $$ = std::move($1); }
  ;

varDecl
  : VAR IDENT SEMI                       { $$ = mkStmt<VarDeclStmt>(@$, std::move($2), nullptr); }
  | VAR IDENT ASSIGN expression SEMI     { $$ = mkStmt<VarDeclStmt>(@$, std::move($2), std::move($4)); }
  ;

funDecl
  : FUN IDENT LPAREN params RPAREN block
        { $$ = mkStmt<FunDeclStmt>(@$, std::move($2), std::move($4), std::move($6)); }
  ;

params
  : %empty                           { }
  | param_list                       { $$ = std::move($1); }
  ;

param_list
  : IDENT                            { $$.push_back(std::move($1)); }
  | param_list COMMA IDENT           { $$ = std::move($1); $$.push_back(std::move($3)); }
  ;

block
  : LBRACE declaration_list RBRACE   { $$ = std::move($2); }
  ;

statement
  : exprStmt                         { $$ = std::move($1); }
  | printStmt                        { $$ = std::move($1); }
  | blockStmt                        { $$ = std::move($1); }
  | ifStmt                           { $$ = std::move($1); }
  | whileStmt                        { $$ = std::move($1); }
  | returnStmt                       { $$ = std::move($1); }
  ;

exprStmt
  : expression SEMI                  { $$ = mkStmt<ExprStmt>(@$, std::move($1)); }
  ;

printStmt
  : PRINT expression SEMI            { $$ = mkStmt<PrintStmt>(@$, std::move($2)); }
  ;

blockStmt
  : block                            { $$ = mkStmt<BlockStmt>(@$, std::move($1)); }
  ;

ifStmt
  : IF LPAREN expression RPAREN statement %prec IFX
        { $$ = mkStmt<IfStmt>(@$, std::move($3), std::move($5), nullptr); }
  | IF LPAREN expression RPAREN statement ELSE statement
        { $$ = mkStmt<IfStmt>(@$, std::move($3), std::move($5), std::move($7)); }
  ;

whileStmt
  : WHILE LPAREN expression RPAREN statement
        { $$ = mkStmt<WhileStmt>(@$, std::move($3), std::move($5)); }
  ;

returnStmt
  : RETURN SEMI                      { $$ = mkStmt<ReturnStmt>(@$, nullptr); }
  | RETURN expression SEMI           { $$ = mkStmt<ReturnStmt>(@$, std::move($2)); }
  ;

expression
  : expression ASSIGN expression {

        if (auto* var = dynamic_cast<VariableExpr*>($1.get())) {
          $$ = mkExpr<AssignExpr>(@$, var->name, std::move($3));
        } else if (auto* idx = dynamic_cast<IndexExpr*>($1.get())) {
          $$ = mkExpr<IndexAssignExpr>(@$, std::move(idx->object), std::move(idx->index), std::move($3));
        } else {
          drv.error(@$, "invalid assignment target");
          YYERROR;
        }
      }
  | expression OR expression         { $$ = mkExpr<LogicalExpr>(@$, Op::Or, std::move($1), std::move($3)); }
  | expression AND expression        { $$ = mkExpr<LogicalExpr>(@$, Op::And, std::move($1), std::move($3)); }
  | expression EQ_EQ expression      { $$ = mkExpr<BinaryExpr>(@$, Op::Eq, std::move($1), std::move($3)); }
  | expression BANG_EQ expression    { $$ = mkExpr<BinaryExpr>(@$, Op::Ne, std::move($1), std::move($3)); }
  | expression LT expression         { $$ = mkExpr<BinaryExpr>(@$, Op::Lt, std::move($1), std::move($3)); }
  | expression LE expression         { $$ = mkExpr<BinaryExpr>(@$, Op::Le, std::move($1), std::move($3)); }
  | expression GT expression         { $$ = mkExpr<BinaryExpr>(@$, Op::Gt, std::move($1), std::move($3)); }
  | expression GE expression         { $$ = mkExpr<BinaryExpr>(@$, Op::Ge, std::move($1), std::move($3)); }
  | expression PLUS expression       { $$ = mkExpr<BinaryExpr>(@$, Op::Add, std::move($1), std::move($3)); }
  | expression MINUS expression      { $$ = mkExpr<BinaryExpr>(@$, Op::Sub, std::move($1), std::move($3)); }
  | expression STAR expression       { $$ = mkExpr<BinaryExpr>(@$, Op::Mul, std::move($1), std::move($3)); }
  | expression SLASH expression      { $$ = mkExpr<BinaryExpr>(@$, Op::Div, std::move($1), std::move($3)); }
  | expression PERCENT expression    { $$ = mkExpr<BinaryExpr>(@$, Op::Mod, std::move($1), std::move($3)); }
  | MINUS expression %prec UMINUS    { $$ = mkExpr<UnaryExpr>(@$, Op::Neg, std::move($2)); }
  | BANG expression                  { $$ = mkExpr<UnaryExpr>(@$, Op::Not, std::move($2)); }
  | call                             { $$ = std::move($1); }
  ;

call
  : primary                              { $$ = std::move($1); }
  | call LPAREN args RPAREN              { $$ = mkExpr<CallExpr>(@$, std::move($1), std::move($3)); }
  | call LBRACKET expression RBRACKET    { $$ = mkExpr<IndexExpr>(@$, std::move($1), std::move($3)); }
  ;

args
  : %empty                           { }
  | arg_list                         { $$ = std::move($1); }
  ;

arg_list
  : expression                       { $$.push_back(std::move($1)); }
  | arg_list COMMA expression        { $$ = std::move($1); $$.push_back(std::move($3)); }
  ;

primary
  : NUMBER                   { $$ = mkExpr<LiteralExpr>(@$, LiteralValue($1)); }
  | STRING                   { $$ = mkExpr<LiteralExpr>(@$, LiteralValue(std::move($1))); }
  | TRUE                     { $$ = mkExpr<LiteralExpr>(@$, LiteralValue(true)); }
  | FALSE                    { $$ = mkExpr<LiteralExpr>(@$, LiteralValue(false)); }
  | NIL                      { $$ = mkExpr<LiteralExpr>(@$, LiteralValue(nullptr)); }
  | IDENT                    { $$ = mkExpr<VariableExpr>(@$, std::move($1)); }
  | LPAREN expression RPAREN { $$ = std::move($2); }
  | LBRACKET args RBRACKET   { $$ = mkExpr<ArrayExpr>(@$, std::move($2)); }
  ;

%%

void mylang::Parser::error(const location_type& loc, const std::string& msg) {
  drv.error(loc, msg);
}
