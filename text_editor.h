
#ifndef TEXT_EDITOR_H
#define TEXT_EDITOR_H

typedef struct node
{
    char *data;
    struct node *prev;
    struct node *next;
} Node;

typedef struct action
{
    char *text;
    int cursorLine;
    int cursorPos;
} Action;

typedef struct dynamic_array_stack
{
    Action *actions;
    int size;
    int capacity;
} DynamicArrayStack;

typedef struct text_editor
{
    Node *head;
    Node *tail;
    Node *cursor;
    int cursorLine;
    int cursorPos;

    char *clipboard;

    DynamicArrayStack undoStack;
    DynamicArrayStack redoStack;

} TextEditor;

// Editor initialization
void init_editor(TextEditor *editor);

// Node creation
Node *create_node(const char *line);
void display_lines(TextEditor *editor);

// Line insertion
int insert_line(TextEditor *editor, const char *line);
int delete_line(TextEditor *editor, int line_no);

void move_cursor_up(TextEditor *editor);
void move_cursor_down(TextEditor *editor);

void move_cursor_left(TextEditor *editor);
void move_cursor_right(TextEditor *editor);
void display_cursor(TextEditor *editor);
int insert_character(TextEditor *editor, char ch);
int delete_character(TextEditor *editor);
int insert_new_line(TextEditor *editor);
int backspace_character(TextEditor *editor);
int open_file(TextEditor *editor, const char *filename);
int save_file(TextEditor *editor, const char *filename);
int search_text(TextEditor *editor, const char *word);
int replace_text(TextEditor *editor, const char *old_word, const char *new_word);

int copy_line(TextEditor *editor);
int cut_line(TextEditor *editor);
int paste_line(TextEditor *editor);


void init_stack(DynamicArrayStack *stack);
int push_stack(DynamicArrayStack *stack, const char *text, int line, int pos);
int pop_stack(DynamicArrayStack *stack, Action *action);

char *create_snapshot(TextEditor *editor);
int restore_snapshot(TextEditor *editor, const char *snapshot,int line, int pos);
int save_undo_state(TextEditor *editor);
int undo(TextEditor *editor);
int redo(TextEditor *editor);

#endif
