import re

with open(r'C:\Users\AV\MediFind\backend\src\main.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Pattern to match createProduct calls with too many arguments
# The function takes 23 params, but calls have 28-30 args
# Extra args: duplicate restrictionLevel + 3-4 empty strings at the end
# We need to remove the last 4-5 arguments from each call

def fix_createproduct_calls(content):
    lines = content.split('\n')
    new_lines = []
    i = 0
    while i < len(lines):
        line = lines[i]
        # Check if this line starts a createProduct call
        if 'productService.createProduct(' in line and not line.strip().startswith('//'):
            # Collect the full call (may span multiple lines)
            call_lines = [line]
            paren_count = line.count('(') - line.count(')')
            j = i + 1
            while j < len(lines) and paren_count > 0:
                next_line = lines[j]
                call_lines.append(next_line)
                paren_count += next_line.count('(') - next_line.count(')')
                j += 1
            
            # Join the call
            call_text = '\n'.join(call_lines)
            
            # Fix the call by removing extra arguments
            # Pattern: ..., "rx", "", "", "", ""  -> remove last 4 args
            fixed_call = re.sub(
                r'(,\s*"rx"\s*,\s*""\s*,\s*""\s*,\s*""\s*,\s*"")\s*\)',
                r')',
                call_text
            )
            # Also handle case without the duplicate rx
            fixed_call = re.sub(
                r'(,\s*""\s*,\s*""\s*,\s*""\s*,\s*"")\s*\)',
                r')',
                fixed_call
            )
            # Also handle case with 3 empty strings
            fixed_call = re.sub(
                r'(,\s*""\s*,\s*""\s*,\s*"")\s*\)',
                r')',
                fixed_call
            )
            
            new_lines.append(fixed_call)
            i = j
        else:
            new_lines.append(line)
            i += 1
    
    return '\n'.join(new_lines)

fixed_content = fix_createproduct_calls(content)

with open(r'C:\Users\AV\MediFind\backend\src\main.cpp', 'w', encoding='utf-8') as f:
    f.write(fixed_content)

print("Fixed main.cpp")