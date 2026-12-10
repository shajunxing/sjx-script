{
    import("nt");
    for (let eno = 0; eno <= 15999; eno++) {
        try {
            print(eno, FormatMessage(eno));
        } catch (err) {
            // print(eno, err);
        }
    }
}