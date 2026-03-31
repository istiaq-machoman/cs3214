SUPPORT=utils.o signal_support.o
CFLAGS=-O1 -g

all: the_pledge the_turn the_prestige sigalrm sigalrm_pending_trick

the_pledge: the_pledge.o $(SUPPORT)
	$(CC) $(CFLAGS) -o $@ $< $(SUPPORT)

the_turn: the_turn.o $(SUPPORT)
	$(CC) $(CFLAGS) -o $@ $< $(SUPPORT)

the_prestige: the_prestige.o $(SUPPORT)
	$(CC) $(CFLAGS) -o $@ $< $(SUPPORT)

sigalrm: sigalrm.o $(SUPPORT)
	$(CC) $(CFLAGS) -o $@ $< $(SUPPORT)

sigalrm_pending_trick: sigalrm_pending_trick.o $(SUPPORT)
	$(CC) $(CFLAGS) -o $@ $< $(SUPPORT)

sigalrm2: sigalrm2.o $(SUPPORT)
	$(CC) $(CFLAGS) -o $@ $< $(SUPPORT)

sigbomb: sigbomb.o $(SUPPORT)
	$(CC) $(CFLAGS) -o $@ $< $(SUPPORT)

whats_at_null: whats_at_null.o $(SUPPORT)
	$(CC) $(CFLAGS) -o $@ $< $(SUPPORT)
