IMAGE ?= desklight-build:lab4

.PHONY: image build clean test coverage sanitize

image:
	docker build -f docker/Dockerfile.lab4 -t $(IMAGE) docker

build: image
	python3 tools/build_id.py
	docker run --rm -v "$(CURDIR):/workspace" -w /workspace \
		--user "$(shell id -u):$(shell id -g)" $(IMAGE) \
		make -C firmware all

clean:
	$(MAKE) -C firmware clean

test:
	python3 tools/check_project.py
	python3 tools/check_capture_fixture.py
	$(MAKE) -C tests test

coverage:
	python3 tools/coverage.py

sanitize:
	$(MAKE) -C tests test BUILD=build/sanitize CFLAGS="-std=c11 -Wall -Wextra -Werror -g -fsanitize=address,undefined -fno-omit-frame-pointer"
