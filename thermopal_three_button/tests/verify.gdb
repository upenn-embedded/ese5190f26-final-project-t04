set confirm off
target sim
load
break *0
run
delete 1
restore logic-test.bin binary 0
break test_done
continue
printf "Assertions reached: %u\n", (unsigned int) case_number
if failed_case != 0
  printf "Failed assertion: %u\n", (unsigned int) failed_case
  quit 1
end
quit 0
