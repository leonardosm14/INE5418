TESTS = \
	simple_transfer.py \
	duplicate_filename.py \
	resume_transfer.py

.PHONY: test

test:
	@for test in $(TESTS); do \
		echo "%%%%%%%%%%%%%%%%%"; \
		echo "Running $$test"; \
		python3 $$test || exit 1; \
	done