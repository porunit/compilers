%{
  #include <cerrno>
  #include <cstdlib>
  #include <cstring>
  #include <string>
  #include "driver.hpp"
  #include "parser.hpp"

  static std::string g_strbuf;

  #define YY_USER_ACTION  drv.location.columns(yyleng);
%}

%option noyywrap nounput noinput
%x STR

digit   [0-9]
alpha   [A-Za-z_]
alnum   [A-Za-z0-9_]
ident   {alpha}{alnum}*
int     {digit}+
float   {digit}+\.{digit}+

%%

%{
  mylang::location& loc = drv.location;
  loc.step();
%}

[ \t\r]+    loc.step();
\n+         { loc.lines(yyleng); loc.step(); }
"//".*      loc.step();

{int}|{float}   return mylang::Parser::make_NUMBER(std::strtod(yytext, nullptr), loc);

{ident}     {
              std::string s(yytext);
              if (s == "var")    return mylang::Parser::make_VAR(loc);
              if (s == "fun")    return mylang::Parser::make_FUN(loc);
              if (s == "if")     return mylang::Parser::make_IF(loc);
              if (s == "else")   return mylang::Parser::make_ELSE(loc);
              if (s == "while")  return mylang::Parser::make_WHILE(loc);
              if (s == "return") return mylang::Parser::make_RETURN(loc);
              if (s == "print")  return mylang::Parser::make_PRINT(loc);
              if (s == "true")   return mylang::Parser::make_TRUE(loc);
              if (s == "false")  return mylang::Parser::make_FALSE(loc);
              if (s == "nil")    return mylang::Parser::make_NIL(loc);
              return mylang::Parser::make_IDENT(s, loc);
            }

\"          { g_strbuf.clear(); BEGIN(STR); }
<STR>\"     { BEGIN(INITIAL); return mylang::Parser::make_STRING(g_strbuf, loc); }
<STR>\\n    g_strbuf += '\n';
<STR>\\t    g_strbuf += '\t';
<STR>\\\"   g_strbuf += '"';
<STR>\\\\   g_strbuf += '\\';
<STR>\n     { drv.error(loc, "unterminated string"); BEGIN(INITIAL); loc.lines(1); loc.step(); }
<STR><<EOF>> { drv.error(loc, "unterminated string"); BEGIN(INITIAL); return mylang::Parser::make_YYEOF(loc); }
<STR>.      g_strbuf += yytext[0];

"=="        return mylang::Parser::make_EQ_EQ(loc);
"!="        return mylang::Parser::make_BANG_EQ(loc);
"<="        return mylang::Parser::make_LE(loc);
">="        return mylang::Parser::make_GE(loc);
"&&"        return mylang::Parser::make_AND(loc);
"||"        return mylang::Parser::make_OR(loc);
"<"         return mylang::Parser::make_LT(loc);
">"         return mylang::Parser::make_GT(loc);
"="         return mylang::Parser::make_ASSIGN(loc);
"!"         return mylang::Parser::make_BANG(loc);
"+"         return mylang::Parser::make_PLUS(loc);
"-"         return mylang::Parser::make_MINUS(loc);
"*"         return mylang::Parser::make_STAR(loc);
"/"         return mylang::Parser::make_SLASH(loc);
"%"         return mylang::Parser::make_PERCENT(loc);

"("         return mylang::Parser::make_LPAREN(loc);
")"         return mylang::Parser::make_RPAREN(loc);
"{"         return mylang::Parser::make_LBRACE(loc);
"}"         return mylang::Parser::make_RBRACE(loc);
"["         return mylang::Parser::make_LBRACKET(loc);
"]"         return mylang::Parser::make_RBRACKET(loc);
","         return mylang::Parser::make_COMMA(loc);
";"         return mylang::Parser::make_SEMI(loc);

.           { drv.error(loc, std::string("unexpected character '") + yytext + "'"); loc.step(); }

<<EOF>>     return mylang::Parser::make_YYEOF(loc);

%%

void mylang::Driver::scan_begin() {
  if (filename.empty() || filename == "-") {
    yyin = stdin;
  } else if (!(yyin = fopen(filename.c_str(), "r"))) {
    std::cerr << "mylang: cannot open " << filename << ": "
              << std::strerror(errno) << "\n";
    std::exit(64);
  }
}

void mylang::Driver::scan_end() {
  if (yyin && yyin != stdin) fclose(yyin);
}
