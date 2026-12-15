
#include <stdlib.h>
#include <string.h>
#include "text_editor.h"

// Initialize the dynamic array stack
void init_stack(DynamicArrayStack *stack)
{
    if (stack == NULL)
    {
        return;
    }

    stack->size = 0;
    stack->capacity = 5;

    // Allocate memory for the initial 5 actions
    stack->actions = malloc(stack->capacity * sizeof(Action));

    // Reset capacity if memory allocation fails
    if (stack->actions == NULL)
    {
        stack->capacity = 0;
    }
}

// Push a new action into the stack
int push_stack(DynamicArrayStack *stack, const char *text, int line, int pos)
{
    // Check for invalid stack, text or memory
    if (stack == NULL || text == NULL || stack->actions == NULL)
    {
        return 0;
    }

    // Increase stack capacity when it becomes full
    if (stack->size == stack->capacity)
    {
        int new_capacity = stack->capacity * 2;

        // Reallocate memory with double the previous capacity
        Action *temp = realloc(stack->actions, new_capacity * sizeof(Action));

        if (temp == NULL)
        {
            return 0;
        }

        stack->actions = temp;
        stack->capacity = new_capacity;
    }

    // Allocate memory to store a copy of the snapshot text
    char *copy = malloc(strlen(text) + 1);

    if (copy == NULL)
    {
        return 0;
    }

    // Copy the snapshot into the newly allocated memory
    strcpy(copy, text);

    // Store the action details at the top of the stack
    stack->actions[stack->size].text = copy;
    stack->actions[stack->size].cursorLine = line;
    stack->actions[stack->size].cursorPos = pos;

    // Increase the stack size after inserting the action
    stack->size++;

    return 1;
}

// Pop the top action from the stack
int pop_stack(DynamicArrayStack *stack, Action *action)
{
    // Check for invalid stack, action or empty stack
    if (stack == NULL || action == NULL || stack->size == 0)
    {
        return 0;
    }

    // Decrease the size to access the top action
    stack->size--;

    // Copy the top action into the caller's structure
    *action = stack->actions[stack->size];

    return 1;
}
